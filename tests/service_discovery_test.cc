#include "LoomApplication.h"
#include "ServiceDiscovery.h"
#include "zookeeperutil.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char **argv)
{
    if (!LoomApplication::Init(argc, argv))
    {
        return 2;
    }

    ZkClient client;
    if (!client.Start())
    {
        std::cerr << "failed to connect to ZooKeeper" << std::endl;
        return 1;
    }

    std::vector<std::string> children;
    if (!client.GetChildren("/UserServiceRpc", &children))
    {
        std::cerr << "failed to read UserServiceRpc children" << std::endl;
        return 1;
    }

    std::sort(children.begin(), children.end());
    for (const std::string &child : children)
    {
        std::cout << "node=" << child << std::endl;
    }

    if (children.empty())
    {
        std::cerr << "no UserServiceRpc instances discovered" << std::endl;
        return 1;
    }

    if (!ServiceDiscovery::GetInstance().Init())
    {
        std::cerr << "service discovery initialization failed" << std::endl;
        return 1;
    }

    const std::string target =
        ServiceDiscovery::GetInstance().GetTargetNode("UserServiceRpc", "probe-key");
    if (target.empty())
    {
        std::cerr << "service discovery returned an empty target" << std::endl;
        return 1;
    }

    std::cout << "initial discovery passed: " << target << std::endl;
    return 0;
}
