#include "zookeeperutil.h"

#include "LoomApplication.h"
#include <chrono>
#include <iostream>
#include <limits>

ZkClient::ZkClient():handle_(nullptr),starting_(false),connected_(false),session_failed_(false){}

ZkClient::~ZkClient()
{
    zhandle_t *handle = nullptr;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        handle = handle_;
        handle_ = nullptr;
        connected_ = false;
    }

    //关闭zooKeeper
    if(handle != nullptr){
        zookeeper_close(handle);
    }
}

bool ZkClient::Start()
{
    const std::string host = LoomApplication::GetConfig().Load("zookeeperip");
    const std::string port = LoomApplication::GetConfig().Load("zookeeperport");

    if(host.empty() || port.empty()){
        std::cerr << "zookeeperip or zookeeperport is missing"
                  << std::endl;
        return false;
    }

    const std::string connection_string = host + ":" + port;
    const auto timeout = std::chrono::seconds(10);

    std::unique_lock<std::mutex> lock(mutex_);

    if(connected_){
        return true;
    }

    if(starting_){
        const bool finished = connected_cv_.wait_for(lock,timeout,
        [this](){return !starting_;});

        if(!finished){
            return false;
        }
    }

    if(handle_ != nullptr){
        const bool signalled = connected_cv_.wait_for(
            lock,timeout,
            [this](){return connected_ || session_failed_;}
        );
        return signalled && connected_;
    }


    starting_ = true;
    session_failed_ = false;
    lock.unlock();

    zhandle_t *new_handle = zookeeper_init(
        connection_string.c_str(),
        &ZkClient::SessionWatcher,
        6000,
        nullptr,
        this,
        0);

        lock.lock();
        handle_ = new_handle;
        starting_ = false;

    if(new_handle == nullptr){
        session_failed_ = true;
        std::cerr << "zookeeper_init failed for "
                  << connection_string << std::endl;
        connected_cv_.notify_all();
        return false;
    }

    connected_cv_.notify_all();

    const bool signalled = connected_cv_.wait_for(
        lock,timeout,
        [this](){return connected_ || session_failed_;}
    );

    if(!signalled || !connected_){
        std::cerr << "ZooKeeper session did not connect to "
                  << connection_string << std::endl;
        return false;
    }

    return true;
}

void ZkClient::SessionWatcher(
    zhandle_t *,
    int type,int state,
    const char*,
    void *watcher_context){
    if(type != ZOO_SESSION_EVENT || watcher_context == nullptr){
        return ;
    }

    auto *client = static_cast<ZkClient*>(watcher_context);
    {
        std::lock_guard<std::mutex> lock(client->mutex_);
        if(state == ZOO_CONNECTED_STATE){
            client->connected_  = true;
            client->session_failed_ = false;
        }else if(state == ZOO_EXPIRED_SESSION_STATE || state == ZOO_AUTH_FAILED_STATE){
            client->connected_ = false;
            client->session_failed_ = true;
        }
    }

    client->connected_cv_.notify_all();
}

zhandle_t *ZkClient::GetConnectedHandle() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    if(!connected_ || handle_ == nullptr){
        return nullptr;
    }

    return handle_;
}

bool ZkClient::Create(const std::string&path,const std::string &data,int flags)
{
    zhandle_t *handle = GetConnectedHandle();

    if(handle == nullptr || path.empty() || data.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())){
        return false;
    }

    char created_path[512] = {};
    const int result = zoo_create(handle, path.c_str(), data.data(), static_cast<int>(data.size()), &ZOO_OPEN_ACL_UNSAFE, flags, created_path, sizeof(created_path));
    return result == ZOK || (flags == 0 && result == ZNODEEXISTS);
}

bool ZkClient::Exists(const std::string &path) const
{
    zhandle_t *handle = GetConnectedHandle();
    if(handle == nullptr || path.empty()){
        return false;
    }

    struct Stat stat;
    return zoo_exists(handle,path.c_str(),0,&stat) == ZOK;
}

bool ZkClient::GetData(const std::string &path,std::string *data) const
{
    zhandle_t *handle = GetConnectedHandle();

    if(handle == nullptr || path.empty() || data == nullptr){
        return false;
    }
    struct Stat stat;
    int result = zoo_exists(handle,path.c_str(),0,&stat);
    if(result != ZOK || stat.dataLength < 0){
        return false;
    }

    std::vector<char> buffer(static_cast<std::size_t>(stat.dataLength) + 1);

    int buffer_length = static_cast<int>(buffer.size());

    result = zoo_get(handle,path.c_str(),0,buffer.data(),&buffer_length,nullptr);
    if(result != ZOK || buffer_length < 0){
        return false;
    }

    data->assign(buffer.data(),static_cast<std::size_t>(buffer_length));
    return true;
}

bool ZkClient::GetChildren(const std::string &path,std::vector<std::string> *children,
      watcher_fn watcher,void *watcher_context) const
{
    zhandle_t *handle = GetConnectedHandle();

    if(handle == nullptr || path.empty() || children == nullptr){
        return false;
    }

    struct String_vector nodes = {0,nullptr};
    const int result = zoo_wget_children(handle,path.c_str(),watcher,watcher_context,&nodes);

    if(result != ZOK){
        if(nodes.data != nullptr){
            deallocate_String_vector(&nodes);
        }
        return false;
    }

    std::vector<std::string> result_children;
    result_children.reserve(static_cast<std::size_t>(nodes.count));

    for(int index = 0;index < nodes.count; ++index){
        result_children.emplace_back(nodes.data[index]);
    }

    deallocate_String_vector(&nodes);
    children->swap(result_children);

    return true;
}
