#include "LoomChannel.h"

#include "LoomApplication.h"
#include "LoomFrameCodec.h"

#ifdef LOOM_ENABLE_ZOOKEEPER
#include "ServiceDiscovery.h"
#include <atomic>
#endif

#include <arpa/inet.h>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace
{
    constexpr std::uint32_t kMaxResponseSize = 8 * 1024 * 1024;

    void Complete(
        google::protobuf::RpcController *controller,
        google::protobuf::Closure *done,
        const std::string &error)
    {
        if (controller != nullptr && !error.empty())
        {
            controller->SetFailed(error);
        }

        if (done != nullptr)
        {
            done->Run();
        }
    }

    bool SendAll(int socket_fd, const std::string &data, std::string *error)
    {
        std::size_t sent = 0;
        while (sent < data.size())
        {
            const ssize_t count = send(
                socket_fd, data.data() + sent, data.size() - sent, 0);

            if (count > 0)
            {
                sent += static_cast<std::size_t>(count);
                continue;
            }

            if (count < 0 && errno == EINTR)
            {
                continue;
            }

            if (error != nullptr)
            {
                *error = "failed to send rpc request";
            }
            return false;
        }
        return true;
    }

    bool ReceiveAll(int socket_fd, void *buffer, std::size_t size, std::string *error)
    {
        std::size_t received = 0;
        char *output = static_cast<char *>(buffer);

        while (received < size)
        {
            const ssize_t count = recv(
                socket_fd, output + received, size - received, 0);

            if (count > 0)
            {
                received += static_cast<std::size_t>(count);
                continue;
            }

            if (count < 0 && errno == EINTR)
            {
                continue;
            }

            if (error != nullptr)
            {
                *error = count == 0 ? "RPC server closed the connection"
                                    : "failed to receive RPC response";
            }

            return false;
        }
        return true;
    }

    bool ParsePort(const std::string &text, std::uint16_t *port, std::string *error)
    {
        if (text.empty() || port == nullptr)
        {
            if (error != nullptr)
            {
                *error = "rpcserverport is missing";
            }
            return false;
        }

        char *end = nullptr;
        errno = 0;

        const long value = std::strtol(text.c_str(), &end, 10);

        if (errno != 0 || end == text.c_str() || *end != '\0' ||
            value < 1 || value > 65535)
        {
            if (error != nullptr)
            {
                *error = "invalid rpcserverport: " + text;
            }
            return false;
        }

        *port = static_cast<std::uint16_t>(value);
        return true;
    }

    int ConnectToServer(
        const std::string &ip, std::uint16_t port, std::string *error)
    {
        const int socket_fd = socket(AF_INET, SOCK_STREAM, 0);

        if (socket_fd < 0)
        {
            if (error != nullptr)
            {
                *error = "failed to create RPC socket";
            }
            return -1;
        }

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);

        if (inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1)
        {
            if (error != nullptr)
            {
                *error = "invalid rpcserverip " + ip;
            }
            close(socket_fd);
            return -1;
        }

        if (connect(
                socket_fd,
                reinterpret_cast<const sockaddr *>(&address),
                sizeof(address)) != 0)
        {
            if (error != nullptr)
            {
                *error = "failed to connect to RPC server " + ip + ":" +
                         std::to_string(port);
            }
            close(socket_fd);
            return -1;
        }

        return socket_fd;
    }
}

void LoomChannel::CallMethod(
    const google::protobuf::MethodDescriptor *method,
    google::protobuf::RpcController *controller,
    const google::protobuf::Message *request,
    google::protobuf::Message *response,
    google::protobuf::Closure *done)
{
    if (method == nullptr || request == nullptr || response == nullptr)
    {
        Complete(controller, done, "RPC method, request, or response is null");
        return;
    }

    std::uint16_t port = 0;
    std::string error;
    std::string ip;
    std::string port_text;

#ifdef LOOM_ENABLE_ZOOKEEPER
    static std::atomic<std::uint64_t> route_counter(0);
    if (!ServiceDiscovery::GetInstance().Init())
    {
        Complete(controller, done, "failed to connect to ZooKeeper");
        return;
    }

    const std::string service_name = method->service()->name();
    const std::string route_key =
        std::to_string(route_counter.fetch_add(1));
    const std::string target =
        ServiceDiscovery::GetInstance().GetTargetNode(service_name, route_key);
    const std::string::size_type separator = target.rfind(':');

    if (target.empty() || separator == std::string::npos ||
        separator == 0 || separator + 1 >= target.size())
    {
        Complete(controller, done, "service discovery returned an invalid node");
        return;
    }

    ip = target.substr(0, separator);
    port_text = target.substr(separator + 1);
#else
    const LoomConfig &config = LoomApplication::GetConfig();
    ip = config.Load("rpcserverip");
    port_text = config.Load("rpcserverport");
#endif

    if (ip.empty() || port_text.empty())
    {
        Complete(controller, done, "rpcserver ip or rpcserverport is missing");
        return;
    }

    if (!ParsePort(port_text, &port, &error))
    {
        Complete(controller, done, error);
        return;
    }

    const int socket_fd = ConnectToServer(ip, port, &error);

    if (socket_fd < 0)
    {
        Complete(controller, done, error);
        return;
    }

    std::string request_bytes;
    if (!request->SerializeToString(&request_bytes))
    {
        close(socket_fd);
        Complete(controller, done, "failed to serialize RPC request");
        return;
    }

    Loom::LoomRpcHeader header;
    header.set_service_name(method->service()->name());
    header.set_method_name(method->name());

    std::string frame;
    if (!LoomFrameCodec::EncodeRequest(header, request_bytes, &frame))
    {
        close(socket_fd);
        Complete(controller, done, "failed to encode RPC request");
        return;
    }

    if (!SendAll(socket_fd, frame, &error))
    {
        close(socket_fd);
        Complete(controller, done, error);
        return;
    }

    std::uint32_t network_response_size = 0;
    if (!ReceiveAll(
            socket_fd, &network_response_size, sizeof(network_response_size), &error))
    {
        close(socket_fd);
        Complete(controller, done, error);
        return;
    }

    const std::uint32_t response_size = ntohl(network_response_size);
    if (response_size > kMaxResponseSize)
    {
        close(socket_fd);
        Complete(controller, done, "rpc response is too large");
        return;
    }

    std::string response_bytes(static_cast<std::size_t>(response_size), '\0');
    if (response_size > 0 &&
        !ReceiveAll(socket_fd, &response_bytes[0], response_bytes.size(), &error))
    {
        close(socket_fd);
        Complete(controller, done, error);
        return;
    }

    close(socket_fd);

    if (!response->ParseFromString(response_bytes))
    {
        Complete(controller, done, "failed to parse RPC response");
        return;
    }

    Complete(controller, done, "");
}
