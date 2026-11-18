#ifndef LOOM_PROVIDER_H
#define LOOM_PROVIDER_H

#include <cstddef>
#include<google/protobuf/descriptor.h>
#include<google/protobuf/service.h>
#include<string>
#include<unordered_map>

#ifdef LOOM_ENABLE_MUDUO
#include <memory>

#include <muduo/net/Buffer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/TcpConnection.h>
#include <muduo/net/TcpServer.h>
#include <muduo/base/Timestamp.h>
#endif


class LoomProvider
{
public:
    LoomProvider() = default;
    ~LoomProvider();

    //接管service的所有权
    void NotifyService(google::protobuf::Service *service);

    //查询已注册服务
    google::protobuf::Service* FindService(const std::string& service_name) const;

    //查询服务方法
    const google::protobuf::MethodDescriptor* FindMethod(const std::string& service_name,const std::string& method_name) const;

#ifdef LOOM_ENABLE_MUDUO
    void Run();
#endif

private:
    struct ServiceInfo
    {
        google::protobuf::Service* service = nullptr;
        std::unordered_map<std::string, const google::protobuf::MethodDescriptor*> method_map;
    };

    std::unordered_map<std::string, ServiceInfo> service_map_;

    #ifdef LOOM_ENABLE_MUDUO
    void OnConnection(const muduo::net::TcpConnectionPtr &connection);

    void OnMessage(
        const muduo::net::TcpConnectionPtr &connection,
        muduo::net::Buffer *buffer,
        muduo::Timestamp receive_time);

    muduo::net::EventLoop event_loop_;
    std::unique_ptr<muduo::net::TcpServer> server_;
#endif
};

#endif
