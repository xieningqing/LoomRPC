#ifndef LOOM_SERVICE_DISCOVERY_H
#define LOOM_SERVICE_DISCOVERY_H

#include "ConsistentHash.h"
#include "zookeeperutil.h"

#include <mutex>
#include <string>
#include <memory>
#include <unordered_map>
#include <vector>

class ServiceDiscovery
{
public:
    static ServiceDiscovery &GetInstance();

    bool Init();
    std::string GetTargetNode(const std::string &service_name,
                              const std::string &key);

private:
    ServiceDiscovery() = default;
    ~ServiceDiscovery() = default;
    ServiceDiscovery(const ServiceDiscovery &) = delete;
    ServiceDiscovery &operator=(const ServiceDiscovery &) = delete;

    bool Refresh(const std::string &service_name);
    static void WatcherCallback(zhandle_t *handle,
                                int type,
                                int state,
                                const char *path,
                                void *watcher_context);

    ZkClient zk_client_;
    std::mutex mutex_;
    std::unordered_map<std::string, std::unique_ptr<ConsistentHash>> rings_;
    std::unordered_map<std::string, std::vector<std::string>> nodes_cache_;
};

#endif
