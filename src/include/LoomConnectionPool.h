#ifndef LOOM_CONNECTION_POOL_H
#define LOOM_CONNECTION_POOL_H

#include "MPMCQueue.h"

#include <atomic>
#include <cstdint>
#include <condition_variable>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

class LoomConnectionPool final
{
public:
    static LoomConnectionPool &GetInstance();

    int BorrowConnection(
        const std::string &ip,
        std::uint16_t port,
        std::string *error = nullptr);

    void ReturnConnection(
        const std::string &ip,
        std::uint16_t port,
        int socket_fd,
        bool bad);

    std::size_t TotalActiveConnections() const;

private:
    struct ConnectionBucket
    {
        explicit ConnectionBucket(std::size_t capacity)
            : free_connections(capacity), active_connections(0)
        {
        }

        MPMCQueue<int> free_connections;
        std::atomic<std::size_t> active_connections;
        mutable std::mutex wait_mutex;
        std::condition_variable wait_cv;
    };

    LoomConnectionPool() = default;
    ~LoomConnectionPool();
    LoomConnectionPool(const LoomConnectionPool &) = delete;
    LoomConnectionPool &operator=(const LoomConnectionPool &) = delete;

    std::shared_ptr<ConnectionBucket> GetBucket(const std::string &key);

    static int Connect(
        const std::string &ip,
        std::uint16_t port,
        std::string *error);

    static std::string MakeKey(
        const std::string &ip,
        std::uint16_t port);

    static constexpr std::size_t kQueueCapacity = 64;
    static constexpr std::size_t kMaxConnectionsPerNode = 64;

    mutable std::mutex buckets_mutex_;
    std::unordered_map<std::string, std::shared_ptr<ConnectionBucket>> buckets_;
};

#endif
