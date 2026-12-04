// 阶段 6 验收：通过 TCP 调用 Login，验证服务端业务执行和响应回传。
#include "LoomFrameCodec.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <string>

#include "user.pb.h"

namespace
{

bool SendAll(int socket_fd, const std::string &data)
{
    std::size_t sent = 0;
    while (sent < data.size())
    {
        const ssize_t count = send(
            socket_fd,
            data.data() + sent,
            data.size() - sent,
            0);

        if (count <= 0)
        {
            return false;
        }

        sent += static_cast<std::size_t>(count);
    }

    return true;
}

bool ReceiveAll(int socket_fd, void *data, std::size_t size)
{
    std::size_t received = 0;
    char *output = static_cast<char *>(data);

    while (received < size)
    {
        const ssize_t count = recv(
            socket_fd,
            output + received,
            size - received,
            0);

        if (count <= 0)
        {
            return false;
        }

        received += static_cast<std::size_t>(count);
    }

    return true;
}

bool ReceiveResponse(int socket_fd, Kuser::LoginResponse *response)
{
    std::uint32_t network_length = 0;
    if (!ReceiveAll(socket_fd, &network_length, sizeof(network_length)))
    {
        return false;
    }

    const std::uint32_t response_length = ntohl(network_length);
    if (response_length == 0 ||
        response_length > 8 * 1024 * 1024)
    {
        return false;
    }

    std::string serialized_response(response_length, '\0');
    if (!ReceiveAll(
            socket_fd,
            &serialized_response[0],
            serialized_response.size()))
    {
        return false;
    }

    return response->ParseFromString(serialized_response);
}

} // namespace

int main()
{
    const int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0)
    {
        std::cerr << "socket failed: " << std::strerror(errno) << std::endl;
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(8000);
    inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);

    if (connect(
            socket_fd,
            reinterpret_cast<sockaddr *>(&address),
            sizeof(address)) != 0)
    {
        std::cerr << "connect failed: " << std::strerror(errno) << std::endl;
        close(socket_fd);
        return 1;
    }

    Kuser::LoginRequest request;
    request.set_name("stage6-user");
    request.set_pwd("stage6-password");

    std::string serialized_request;
    if (!request.SerializeToString(&serialized_request))
    {
        close(socket_fd);
        return 1;
    }

    Loom::LoomRpcHeader header;
    header.set_service_name("UserServiceRpc");
    header.set_method_name("Login");

    std::string frame;
    if (!LoomFrameCodec::EncodeRequest(header, serialized_request, &frame) ||
        !SendAll(socket_fd, frame))
    {
        close(socket_fd);
        return 1;
    }

    Kuser::LoginResponse response;
    const bool received = ReceiveResponse(socket_fd, &response);
    close(socket_fd);

    if (!received || !response.success() || response.result().errcode() != 0)
    {
        std::cerr << "Login response was not successful" << std::endl;
        return 1;
    }

    std::cout << "stage 6 rpc e2e passed" << std::endl;
    return 0;
}
