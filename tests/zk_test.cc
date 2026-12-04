// 阶段 7 验收：验证连接、节点创建、节点读取和临时节点生命周期。
#include "zookeeperutil.h"
#include "LoomApplication.h"

#include <zookeeper/zookeeper.h>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

namespace
{

bool CheckCreateAndRead(const std::string &child_path)
{
    ZkClient client;
    if (!client.Start())
    {
        std::cerr << "failed to connect to ZooKeeper" << std::endl;
        return false;
    }

    static const std::string parent_path = "/LoomRPCStage7";
    if (!client.Create(parent_path, "", 0))
    {
        std::cerr << "failed to create persistent parent node" << std::endl;
        return false;
    }

    static const std::string expected_data = "stage7-ephemeral-data";
    if (!client.Create(
            child_path,
            expected_data,
            ZOO_EPHEMERAL))
    {
        std::cerr << "failed to create ephemeral test node" << std::endl;
        return false;
    }

    std::string actual_data;
    if (!client.GetData(child_path, &actual_data) ||
        actual_data != expected_data)
    {
        std::cerr << "ephemeral node data did not round-trip" << std::endl;
        return false;
    }

    std::vector<std::string> children;
    if (!client.GetChildren(parent_path, &children, nullptr, nullptr))
    {
        std::cerr << "failed to read test parent children" << std::endl;
        return false;
    }

    const std::string child_name = child_path.substr(
        child_path.find_last_of('/') + 1);
    if (std::find(children.begin(), children.end(), child_name) ==
        children.end())
    {
        std::cerr << "ephemeral node is missing from parent child list"
                  << std::endl;
        return false;
    }

    return true;
}

bool CheckEphemeralNodeRemoved(const std::string &child_path)
{
    ZkClient client;
    if (!client.Start())
    {
        std::cerr << "failed to reconnect to ZooKeeper" << std::endl;
        return false;
    }

    // Session close removes ephemeral nodes asynchronously on the server.
    for (int attempt = 0; attempt < 20; ++attempt)
    {
        if (!client.Exists(child_path))
        {
            return true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }

    std::cerr << "ephemeral node still exists after client shutdown"
              << std::endl;
    return false;
}

} // namespace

int main(int argc, char **argv)
{
    if (!LoomApplication::Init(argc, argv))
    {
        return 2;
    }

    const std::string child_path =
        "/LoomRPCStage7/session_" + std::to_string(getpid());

    {
        if (!CheckCreateAndRead(child_path))
        {
            return 1;
        }
    }

    if (!CheckEphemeralNodeRemoved(child_path))
    {
        return 1;
    }

    std::cout << "stage 7 zookeeper client passed" << std::endl;
    return 0;
}
