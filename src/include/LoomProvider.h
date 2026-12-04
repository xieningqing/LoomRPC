#ifndef LOOM_PROVIDER_H
#define LOOM_PROVIDER_H

#include "google/protobuf/stubs/callback.h"
#include <functional>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/service.h>
#include <string>
#include <unordered_map>
#include <utility>


#ifdef LOOM_ENABLE_MUDUO
#include "LoomFrameCodec.h"
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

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
    void Stop();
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

    void StartWorkers();
    void StopWorkers();
    void DispatchFrame(
        const muduo::net::TcpConnectionPtr &connection,
        LoomDecodedFrame frame);
    void HandleFrame(
        const muduo::net::TcpConnectionPtr &connection,
        const LoomDecodedFrame &frame);

    muduo::net::EventLoop event_loop_;
    std::unique_ptr<muduo::net::TcpServer> server_;
    std::mutex work_mutex_;
    std::condition_variable work_cv_;
    std::deque<std::function<void()>> work_queue_;
    std::vector<std::thread> worker_threads_;
    bool workers_stopping_ = false;

    std::shared_ptr<LoomFrameDecoder> GetDecoder(
        const muduo::net::TcpConnectionPtr &connection);

    void SendRpcResponse(
        const muduo::net::TcpConnectionPtr &connection,
        google::protobuf::Message *response,
        google::protobuf::Message *request);
#endif
};

#endif
