#include "LoomConnectionPool.h"

#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

constexpr std::size_t LoomConnectionPool::kQueueCapacity;
constexpr std::size_t LoomConnectionPool::kMaxConnectionsPerNode;

LoomConnectionPool &LoomConnectionPool::GetInstance()
{
    static LoomConnectionPool instance;
    return instance;
}

LoomConnectionPool::~LoomConnectionPool()
{
    std::lock_guard<std::mutex> lock(buckets_mutex_);
    for (const auto &entry : buckets_)
    {
        int socket_fd = -1;
        while (entry.second->free_connections.pop(&socket_fd))
        {
            close(socket_fd);
            entry.second->active_connections.fetch_sub(
                1, std::memory_order_relaxed);
        }
    }
}

std::string LoomConnectionPool::MakeKey(
    const std::string &ip,
    std::uint16_t port)
{
    return ip + ":" + std::to_string(port);
}

std::shared_ptr<LoomConnectionPool::ConnectionBucket>
LoomConnectionPool::GetBucket(const std::string &key)
{
    std::lock_guard<std::mutex> lock(buckets_mutex_);
    auto iterator = buckets_.find(key);
    if (iterator != buckets_.end())
    {
        return iterator->second;
    }

    auto bucket = std::make_shared<ConnectionBucket>(kQueueCapacity);
    buckets_.emplace(key, bucket);
    return bucket;
}

int LoomConnectionPool::Connect(
    const std::string &ip,
    std::uint16_t port,
    std::string *error)
{
    const int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0)
    {
        if (error != nullptr)
        {
            *error = "failed to create RPC socket";
        }
        return -1;
    }

    int no_delay = 1;
    setsockopt(
        socket_fd,
        IPPROTO_TCP,
        TCP_NODELAY,
        &no_delay,
        sizeof(no_delay));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);

    if (inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1)
    {
        if (error != nullptr)
        {
            *error = "invalid rpcserverip " + ip;
        }
        close(socket_fd);
        return -1;
    }

    if (connect(
            socket_fd,
            reinterpret_cast<const sockaddr *>(&address),
            sizeof(address)) != 0)
    {
        if (error != nullptr)
        {
            *error = "failed to connect to RPC server " + ip + ":" +
                     std::to_string(port) + ": " + std::strerror(errno);
        }
        close(socket_fd);
        return -1;
    }

    return socket_fd;
}

int LoomConnectionPool::BorrowConnection(
    const std::string &ip,
    std::uint16_t port,
    std::string *error)
{
    const std::shared_ptr<ConnectionBucket> bucket =
        GetBucket(MakeKey(ip, port));

    for (;;)
    {
        int socket_fd = -1;
        if (bucket->free_connections.pop(&socket_fd))
        {
            return socket_fd;
        }

        std::size_t current =
            bucket->active_connections.load(std::memory_order_relaxed);
        bool reserved = false;
        while (current < kMaxConnectionsPerNode)
        {
            if (bucket->active_connections.compare_exchange_weak(
                    current,
                    current + 1,
                    std::memory_order_acquire,
                    std::memory_order_relaxed))
            {
                reserved = true;
                break;
            }
        }

        if (reserved)
        {
            socket_fd = Connect(ip, port, error);
            if (socket_fd >= 0)
            {
                return socket_fd;
            }

            bucket->active_connections.fetch_sub(
                1, std::memory_order_release);
            bucket->wait_cv.notify_one();
            return -1;
        }

        std::unique_lock<std::mutex> lock(bucket->wait_mutex);
        bucket->wait_cv.wait_for(lock, std::chrono::milliseconds(100));
    }
}

void LoomConnectionPool::ReturnConnection(
    const std::string &ip,
    std::uint16_t port,
    int socket_fd,
    bool bad)
{
    if (socket_fd < 0)
    {
        return;
    }

    const std::shared_ptr<ConnectionBucket> bucket =
        GetBucket(MakeKey(ip, port));

    if (bad || !bucket->free_connections.push(socket_fd))
    {
        close(socket_fd);
        bucket->active_connections.fetch_sub(
            1, std::memory_order_release);
    }
    bucket->wait_cv.notify_one();
}

std::size_t LoomConnectionPool::TotalActiveConnections() const
{
    std::lock_guard<std::mutex> lock(buckets_mutex_);
    std::size_t total = 0;
    for (const auto &entry : buckets_)
    {
        total += entry.second->active_connections.load(
            std::memory_order_relaxed);
    }
    return total;
}
