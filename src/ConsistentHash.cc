#include "ConsistentHash.h"

#include <algorithm>

ConsistentHash::ConsistentHash(std::size_t virtual_nodes)
    : virtual_nodes_(virtual_nodes == 0 ? 1 : virtual_nodes)
{
}

std::uint32_t ConsistentHash::Hash(const std::string &value)
{
    std::uint32_t hash = 2166136261u;
    for (unsigned char byte : value)
    {
        hash ^= byte;
        hash *= 16777619u;
    }
    return hash;
}

void ConsistentHash::AddNodeLocked(const std::string &node)
{
    for (std::size_t replica = 0; replica < virtual_nodes_; ++replica)
    {
        std::uint32_t point = Hash(node + "#" + std::to_string(replica));
        while (ring_.find(point) != ring_.end())
        {
            ++point;
        }
        ring_[point] = node;
    }
}

void ConsistentHash::UpdateNodes(const std::vector<std::string> &nodes)
{
    std::lock_guard<std::mutex> lock(mutex_);
    nodes_ = nodes;
    std::sort(nodes_.begin(), nodes_.end());
    nodes_.erase(std::unique(nodes_.begin(), nodes_.end()), nodes_.end());
    ring_.clear();
    for (const std::string &node : nodes_)
    {
        if (!node.empty())
        {
            AddNodeLocked(node);
        }
    }
}

std::string ConsistentHash::GetTargetNode(const std::string &key) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (ring_.empty())
    {
        return std::string();
    }
    auto iterator = ring_.lower_bound(Hash(key));
    if (iterator == ring_.end())
    {
        iterator = ring_.begin();
    }
    return iterator->second;
}
