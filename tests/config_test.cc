// 阶段 2 验收：只验证配置入口和 Controller 状态，不依赖网络模块。
#include <iostream>
#include <string>

#include "LoomApplication.h"
#include "LoomController.h"

namespace
{

bool CheckConfig()
{
    const LoomConfig &config = LoomApplication::GetConfig();

    if (config.Load("rpcserverip") != "127.0.0.1")
    {
        std::cerr << "unexpected rpcserverip" << std::endl;
        return false;
    }

    if (config.Load("rpcserverport") != "8000")
    {
        std::cerr << "unexpected rpcserverport" << std::endl;
        return false;
    }

    if (config.Load("zookeeperip") != "127.0.0.1")
    {
        std::cerr << "unexpected zookeeperip" << std::endl;
        return false;
    }

    if (config.Load("zookeeperport") != "2181")
    {
        std::cerr << "unexpected zookeeperport" << std::endl;
        return false;
    }

    return config.Load("missing_key").empty();
}

bool CheckController()
{
    LoomController controller;

    if (controller.Failed() || !controller.ErrorText().empty())
    {
        std::cerr << "controller is not clean initially" << std::endl;
        return false;
    }

    controller.SetFailed("stage 2 failure");
    if (!controller.Failed() || controller.ErrorText() != "stage 2 failure")
    {
        std::cerr << "controller failure state was not recorded" << std::endl;
        return false;
    }

    controller.Reset();
    if (controller.Failed() || !controller.ErrorText().empty())
    {
        std::cerr << "controller reset did not clear failure state" << std::endl;
        return false;
    }

    return true;
}

} // namespace

int main(int argc, char **argv)
{
    // Init 负责解析 -i 并加载配置；失败时由测试进程返回非零退出码。
    if (!LoomApplication::Init(argc, argv))
    {
        return 2;
    }

    if (!CheckConfig() || !CheckController())
    {
        return 1;
    }

    std::cout << "stage 2 config and controller passed" << std::endl;
    return 0;
}
