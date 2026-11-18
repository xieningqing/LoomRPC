#include "LoomProvider.h"

#include "LoomApplication.h"

#include <iostream>
#include <memory>
#include <utility>

#ifdef LOOM_ENABLE_MUDUO
#include <cstdlib>
#endif

LoomProvider::~LoomProvider()
{
#ifdef LOOM_ENABLE_MUDUO
    // 退出事件循环后先销毁 TcpServer，避免它继续使用 EventLoop。
    server_.reset();
    event_loop_.quit();
#endif

    // NotifyService 接管服务对象所有权。
    for (auto &entry : service_map_)
    {
        delete entry.second.service;
        entry.second.service = nullptr;
    }
}

void LoomProvider::NotifyService(google::protobuf::Service *service)
{
    if (service == nullptr)
    {
        std::cerr << "cannot register a null service" << std::endl;
        return;
    }

    for (const auto &entry : service_map_)
    {
        if (entry.second.service == service)
        {
            std::cerr << "service object is already registered"
                      << std::endl;
            return;
        }
    }

    // 注册失败时由 unique_ptr 自动释放传入的服务对象。
    std::unique_ptr<google::protobuf::Service> owned_service(service);

    const google::protobuf::ServiceDescriptor *descriptor =
        service->GetDescriptor();

    if (descriptor == nullptr || descriptor->name().empty())
    {
        std::cerr << "service descriptor is invalid" << std::endl;
        return;
    }

    const std::string service_name = descriptor->name();

    if (service_map_.find(service_name) != service_map_.end())
    {
        std::cerr << "service already registered: "
                  << service_name << std::endl;
        return;
    }

    ServiceInfo service_info;
    service_info.service = owned_service.get();

    std::cout << "service_name=" << service_name << std::endl;

    for (int index = 0; index < descriptor->method_count(); ++index)
    {
        const google::protobuf::MethodDescriptor *method =
            descriptor->method(index);

        if (method == nullptr)
        {
            continue;
        }

        service_info.method_map.emplace(method->name(), method);
        std::cout << "method_name=" << method->name() << std::endl;
    }

    service_map_.emplace(service_name, std::move(service_info));

    // 注册表已经接管服务对象。
    owned_service.release();
}

google::protobuf::Service *LoomProvider::FindService(
    const std::string &service_name) const
{
    const auto iterator = service_map_.find(service_name);

    if (iterator == service_map_.end())
    {
        return nullptr;
    }

    return iterator->second.service;
}

const google::protobuf::MethodDescriptor *LoomProvider::FindMethod(
    const std::string &service_name,
    const std::string &method_name) const
{
    const auto service_iterator = service_map_.find(service_name);

    if (service_iterator == service_map_.end())
    {
        return nullptr;
    }

    const auto method_iterator =
        service_iterator->second.method_map.find(method_name);

    if (method_iterator == service_iterator->second.method_map.end())
    {
        return nullptr;
    }

    return method_iterator->second;
}

#ifdef LOOM_ENABLE_MUDUO

void LoomProvider::Run()
{
    const LoomConfig &config = LoomApplication::GetConfig();
    const std::string ip = config.Load("rpcserverip");
    const std::string port_text = config.Load("rpcserverport");

    if (ip.empty() || port_text.empty())
    {
        std::cerr << "rpcserverip or rpcserverport is missing"
                  << std::endl;
        return;
    }

    const int port = std::atoi(port_text.c_str());

    if (port <= 0 || port > 65535)
    {
        std::cerr << "invalid rpcserverport: "
                  << port_text << std::endl;
        return;
    }

    muduo::net::InetAddress address(ip, port);

    server_ = std::make_unique<muduo::net::TcpServer>(
        &event_loop_,
        address,
        "LoomProvider");

    // 阶段四只验证网络骨架，因此暂时使用单个 I/O 线程。
    server_->setThreadNum(1);

    server_->setConnectionCallback(
        [this](const muduo::net::TcpConnectionPtr &connection) {
            OnConnection(connection);
        });

    server_->setMessageCallback(
        [this](
            const muduo::net::TcpConnectionPtr &connection,
            muduo::net::Buffer *buffer,
            muduo::Timestamp receive_time) {
            OnMessage(connection, buffer, receive_time);
        });

    server_->start();

    std::cout << "LoomProvider listening on "
              << ip << ":" << port << std::endl;

    // Run 是阻塞入口，直到 EventLoop 被退出。
    event_loop_.loop();
}

void LoomProvider::OnConnection(
    const muduo::net::TcpConnectionPtr &connection)
{
    if (connection->connected())
    {
        std::cout << "connection established: "
                  << connection->peerAddress().toIpPort()
                  << std::endl;
    }
    else
    {
        std::cout << "connection closed: "
                  << connection->peerAddress().toIpPort()
                  << std::endl;
    }
}

void LoomProvider::OnMessage(
    const muduo::net::TcpConnectionPtr &connection,
    muduo::net::Buffer *buffer,
    muduo::Timestamp receive_time)
{
    (void)connection;
    (void)receive_time;

    std::cout << "received "
              << buffer->readableBytes()
              << " bytes" << std::endl;

    // 阶段四还不解析 RPC 协议，先消费收到的字节，避免 Buffer 无限增长。
    buffer->retrieveAll();
}

#endif