#include "ConsistentHash.h"

#include <iostream>
#include <string>

int main()
{
    ConsistentHash ring;
    ring.UpdateNodes({"127.0.0.1:8000", "127.0.0.1:8001"});

    const std::string first = ring.GetTargetNode("stable-key");
    if (first.empty() || first != ring.GetTargetNode("stable-key"))
    {
        std::cerr << "consistent hash is not stable" << std::endl;
        return 1;
    }

    ring.UpdateNodes({"127.0.0.1:8001"});
    if (ring.GetTargetNode("stable-key") != "127.0.0.1:8001")
    {
        std::cerr << "removed node was selected" << std::endl;
        return 1;
    }

    ring.UpdateNodes({});
    if (!ring.GetTargetNode("stable-key").empty())
    {
        std::cerr << "empty node set returned a target" << std::endl;
        return 1;
    }

    std::cout << "stage 11 consistent hash passed" << std::endl;
    return 0;
}
