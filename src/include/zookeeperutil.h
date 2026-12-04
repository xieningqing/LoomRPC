#ifndef LOOM_ZOOKEEPERUTIL_H
#define LOOM_ZOOKEEPERUTIL_H

#include <zookeeper/zookeeper.h>
#include <condition_variable>
#include <mutex>
#include <string>
#include <vector>

// ZooKeeper C 客户端封装。对象持有一个会话；析构时关闭会话，
// 由此创建的临时节点会随会话结束自动删除。
class ZkClient
{
public:
    ZkClient();
    ~ZkClient();

    ZkClient(const ZkClient&) = delete;
    ZkClient &operator=(const ZkClient &) = delete;

    // 读取LoomApplication中的zookeeperip ,port
    bool Start();

    // 创建节点。已存在的持久节点视为成功；已存在的临时节点返回失败。
    bool Create(const std::string &path,const std::string &data,int flags = 0);

    bool Exists(const std::string &path) const;

     // 用输出参数返回节点数据，保留空字符串数据与读取失败的区别。
     bool GetData(const std::string &path,std::string *data) const;

     //返回子节点
     bool GetChildren(const std::string& path,std::vector<std::string> *children,watcher_fn watcher = nullptr,
                     void *watcher_context = nullptr) const;

private:
    static void SessionWatcher(zhandle_t *handle,int type,int state,const char *path,void *watcher_context);

    zhandle_t *GetConnectedHandle() const;



private:
        mutable std::mutex mutex_;
        std::condition_variable  connected_cv_;
        zhandle_t *handle_;
        bool starting_;
        bool connected_;
        bool session_failed_;
};

#endif