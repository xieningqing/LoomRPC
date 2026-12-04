#include "LoomProvider.h"
#include "LoomFrameCodec.h"
#include "LoomApplication.h"
#include "LoomController.h"

#include <iostream>
#include <memory>
#include <utility>

#ifdef LOOM_ENABLE_MUDUO
#include <arpa/inet.h>
#include <cstring>
#include <cstdlib>
#include<boost/any.hpp>
#include <limits>
#endif

#ifdef LOOM_ENABLE_ZOOKEEPER
#include "zookeeperutil.h"
#endif

#ifdef LOOM_ENABLE_MUDUO
namespace
{
    class LoomClosure final : public google::protobuf::Closure
    {
    public:
        explicit LoomClosure(std::function<void()> callback) : callback_(std::move(callback)){}

        void Run() override
        {
            callback_();
            delete this;
        }
    private:
        std::function<void()> callback_;
    };
}
#endif


LoomProvider::~LoomProvider()
{
#ifdef LOOM_ENABLE_MUDUO
    StopWorkers();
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

void LoomProvider::StartWorkers()
{
    std::lock_guard<std::mutex> lock(work_mutex_);
    if (!worker_threads_.empty())
    {
        return;
    }

    workers_stopping_ = false;
    constexpr std::size_t kWorkerCount = 4;
    for (std::size_t index = 0; index < kWorkerCount; ++index)
    {
        worker_threads_.emplace_back([this]() {
            for (;;)
            {
                std::function<void()> task;
                {
                    std::unique_lock<std::mutex> lock(work_mutex_);
                    work_cv_.wait(lock, [this]() {
                        return workers_stopping_ || !work_queue_.empty();
                    });

                    if (workers_stopping_ && work_queue_.empty())
                    {
                        return;
                    }

                    task = std::move(work_queue_.front());
                    work_queue_.pop_front();
                }
                task();
            }
        });
    }
}

void LoomProvider::StopWorkers()
{
    {
        std::lock_guard<std::mutex> lock(work_mutex_);
        if (worker_threads_.empty())
        {
            work_queue_.clear();
            workers_stopping_ = false;
            return;
        }
        workers_stopping_ = true;
    }

    work_cv_.notify_all();
    for (std::thread &worker : worker_threads_)
    {
        if (worker.joinable())
        {
            worker.join();
        }
    }

    std::lock_guard<std::mutex> lock(work_mutex_);
    worker_threads_.clear();
    work_queue_.clear();
    workers_stopping_ = false;
}

void LoomProvider::DispatchFrame(
    const muduo::net::TcpConnectionPtr &connection,
    LoomDecodedFrame frame)
{
    {
        std::lock_guard<std::mutex> lock(work_mutex_);
        if (workers_stopping_)
        {
            return;
        }

        work_queue_.emplace_back(
            [this, connection, frame = std::move(frame)]() {
                HandleFrame(connection, frame);
            });
    }
    work_cv_.notify_one();
}

void LoomProvider::HandleFrame(
    const muduo::net::TcpConnectionPtr &connection,
    const LoomDecodedFrame &frame)
{
    const std::string service_name = frame.header.service_name();
    const std::string method_name = frame.header.method_name();

    google::protobuf::Service *service = FindService(service_name);
    const google::protobuf::MethodDescriptor *method =
        FindMethod(service_name, method_name);

    if (service == nullptr || method == nullptr)
    {
        std::cerr << "RPC method not found: "
                  << service_name << "." << method_name << std::endl;
        connection->shutdown();
        return;
    }

    google::protobuf::Message *request =
        service->GetRequestPrototype(method).New();
    google::protobuf::Message *response =
        service->GetResponsePrototype(method).New();

    if (!request->ParseFromString(frame.args))
    {
        delete request;
        delete response;
        std::cerr << "request body parse failed" << std::endl;
        connection->shutdown();
        return;
    }

    auto *done = new LoomClosure([this, connection, response, request]() {
        SendRpcResponse(connection, response, request);
    });

    LoomController controller;
    service->CallMethod(
        method,
        &controller,
        request,
        response,
        done);
}

void LoomProvider::Stop()
{
    event_loop_.quit();
}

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
#ifdef LOOM_ENABLE_ZOOKEEPER
    ZkClient zk_client;
    if(!zk_client.Start()){
        std::cerr << "failed to connect to ZooKeeper; provider will not start"
                  << std::endl;
        return;
    }
    const std::string instance = ip + ":" + std::to_string(port);

    for(const auto &entry: service_map_){
        const std::string service_path = "/" + entry.first;
        const std::string instance_path = service_path +"/" + instance;

        if(!zk_client.Create(service_path,"",0)){
            std::cerr <<"fail to create service node:" << service_path <<std::endl;
            return;
        }

        if(!zk_client.Create(instance_path,instance,ZOO_EPHEMERAL)){
            std::cerr << "failed to register service instance: "
                      << instance_path << std::endl;
            return;
        }
    }
#endif
    StartWorkers();
    server_->start();

    std::cout << "LoomProvider listening on "
              << ip << ":" << port << std::endl;

    // Run 是阻塞入口，直到 EventLoop 被退出。
    event_loop_.loop();
    StopWorkers();
}


std::shared_ptr<LoomFrameDecoder> LoomProvider::GetDecoder(const muduo::net::TcpConnectionPtr &connection)
{
    const boost::any &context = connection->getContext();

    if(!context.empty()){
        return boost::any_cast<std::shared_ptr<LoomFrameDecoder>>(context);
    }

    auto decoder = std::make_shared<LoomFrameDecoder>();

    connection->setContext(decoder);
    return decoder;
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
    (void)receive_time;

    std::shared_ptr<LoomFrameDecoder> decoder;

    try{
        decoder = GetDecoder(connection);
    }catch(const boost::bad_any_cast &){
        std::cerr << "connection context has an invalid type"
                  << std::endl;
        connection->shutdown();
        return;
    }

    std::vector<LoomDecodedFrame> frames;

    if(!decoder->Feed(buffer->peek(),buffer->readableBytes(),&frames)){
        std::cerr << "invalid RPC frame" << std::endl;
        buffer->retrieveAll();
        connection->shutdown();
        return;
    }

    buffer->retrieveAll();

    for (const LoomDecodedFrame &frame : frames)
    {
        DispatchFrame(connection, frame);
    }
}

void LoomProvider::SendRpcResponse(
    const muduo::net::TcpConnectionPtr &connection,
    google::protobuf::Message *response,
    google::protobuf::Message *request)
{
    std::string response_bytes;

    if(!response->SerializeToString(&response_bytes)){
        std::cerr << "response serialization failed" << std::endl;

        delete response;
        delete request;
        connection->shutdown();
        return;
    }

    if (response_bytes.size() >
        std::numeric_limits<std::uint32_t>::max())
    {
        std::cerr << "response is too large"
                  << std::endl;

        delete response;
        delete request;
        connection->shutdown();
        return;
    }
    const std::uint32_t response_length = static_cast<std::uint32_t>(response_bytes.size());

    const std::uint32_t network_length = htonl(response_length);

    std::string output;
    output.resize(4 + response_bytes.size());

    std::memcpy(&output[0],&network_length,sizeof(network_length));

    if (!response_bytes.empty())
    {
        std::memcpy(
            &output[4],
            response_bytes.data(),
            response_bytes.size());
    }

    connection->send(output);

    delete response;
    delete request;
}

#endif
