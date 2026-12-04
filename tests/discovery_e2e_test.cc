#include "LoomApplication.h"
#include "LoomController.h"
#include "LoomChannel.h"
#include "user.pb.h"

#include <chrono>
#include <iostream>
#include <thread>

namespace
{
bool RunRequests(Kuser::UserServiceRpc_Stub *stub, int first, int count)
{
    for (int index = first; index < first + count; ++index)
    {
        LoomController controller;
        Kuser::LoginRequest request;
        Kuser::LoginResponse response;
        request.set_name("stage11-user-" + std::to_string(index));
        request.set_pwd("stage11-password");

        stub->Login(&controller, &request, &response, nullptr);
        if (controller.Failed() || !response.success() ||
            response.result().errcode() != 0)
        {
            std::cerr << "discovery RPC failed at request " << index
                      << ": " << controller.ErrorText() << std::endl;
            return false;
        }
    }
    return true;
}
} // namespace

int main(int argc, char **argv)
{
    if (!LoomApplication::Init(argc, argv))
    {
        return 2;
    }

    LoomChannel channel;
    Kuser::UserServiceRpc_Stub stub(&channel);

    if (!RunRequests(&stub, 0, 500))
    {
        return 1;
    }

    std::cout << "stage 11 initial batch passed" << std::endl;
    std::cout.flush();
    std::this_thread::sleep_for(std::chrono::seconds(2));

    if (!RunRequests(&stub, 500, 500))
    {
        return 1;
    }

    std::cout << "stage 11 discovery failover e2e passed" << std::endl;
    return 0;
}
