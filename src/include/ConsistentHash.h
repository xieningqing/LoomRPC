#ifndef LOOM_CONSISTENT_HASH_H
#define LOOM_CONSISTENT_HASH_H

#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <vector>

class ConsistentHash
{
public:
    explicit ConsistentHash(std::size_t virtual_nodes = 100);

    void UpdateNodes(const std::vector<std::string> &nodes);
    std::string GetTargetNode(const std::string &key) const;

private:
    static std::uint32_t Hash(const std::string &value);
    void AddNodeLocked(const std::string &node);

    const std::size_t virtual_nodes_;
    mutable std::mutex mutex_;
    std::map<std::uint32_t, std::string> ring_;
    std::vector<std::string> nodes_;
};

#endif
