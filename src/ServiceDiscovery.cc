#include "ServiceDiscovery.h"

ServiceDiscovery &ServiceDiscovery::GetInstance()
{
    static ServiceDiscovery instance;
    return instance;
}

bool ServiceDiscovery::Init()
{
    return zk_client_.Start();
}

bool ServiceDiscovery::Refresh(const std::string &service_name)
{
    std::vector<std::string> nodes;
    const std::string path = "/" + service_name;
    if (!zk_client_.GetChildren(path, &nodes,
                                &ServiceDiscovery::WatcherCallback, this))
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    auto iterator = rings_.find(service_name);
    if (iterator == rings_.end())
    {
        iterator = rings_.emplace(service_name, std::unique_ptr<ConsistentHash>(new ConsistentHash())).first;
    }
    iterator->second->UpdateNodes(nodes);
    nodes_cache_[service_name] = nodes;
    return true;
}

std::string ServiceDiscovery::GetTargetNode(
    const std::string &service_name, const std::string &key)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto iterator = rings_.find(service_name);
        if (iterator != rings_.end())
        {
            const std::string target = iterator->second->GetTargetNode(key);
            if (!target.empty())
            {
                return target;
            }
        }
    }

    if (!Refresh(service_name))
    {
        return std::string();
    }

    std::lock_guard<std::mutex> lock(mutex_);
    return rings_.at(service_name)->GetTargetNode(key);
}

void ServiceDiscovery::WatcherCallback(
    zhandle_t *,
    int type,
    int state,
    const char *path,
    void *watcher_context)
{
    if (type != ZOO_CHILD_EVENT ||
        state == ZOO_EXPIRED_SESSION_STATE ||
        path == nullptr ||
        watcher_context == nullptr)
    {
        return;
    }

    auto *discovery = static_cast<ServiceDiscovery *>(watcher_context);
    const std::string path_string(path);
    if (path_string.size() <= 1 || path_string.front() != '/')
    {
        return;
    }
    discovery->Refresh(path_string.substr(1));
}
