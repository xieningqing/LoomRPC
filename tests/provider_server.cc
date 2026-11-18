// 阶段 4 测试入口：启动 LoomProvider，供验收脚本检查 TCP 连接生命周期。
#include "LoomApplication.h"
#include "LoomProvider.h"

#include <iostream>

int main(int argc, char **argv)
{
    if (!LoomApplication::Init(argc, argv))
    {
        return 2;
    }

    LoomProvider provider;
    std::cout << "stage 4 provider server starting" << std::endl;
    provider.Run();
    return 0;
}
