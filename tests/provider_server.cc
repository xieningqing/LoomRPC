// 阶段 6 测试入口：启动带测试业务的 LoomProvider，供端到端测试调用。
#include "LoomApplication.h"
#include "LoomProvider.h"
#include "user.pb.h"

#include <chrono>
#include <csignal>
#include <iostream>
#include <thread>

namespace
{
volatile std::sig_atomic_t stop_requested = 0;

void RequestStop(int)
{
    stop_requested = 1;
}
}

namespace
{

class TestUserService final : public Kuser::UserServiceRpc
{
public:
    void Login(::google::protobuf::RpcController *,
               const ::Kuser::LoginRequest *,
               ::Kuser::LoginResponse *response,
               ::google::protobuf::Closure *done) override
    {
        // 阶段六只验证 RPC 执行链，业务逻辑固定返回成功。
        response->mutable_result()->set_errcode(0);
        response->mutable_result()->set_errmsg("");
        response->set_success(true);
        done->Run();
    }

    void Register(::google::protobuf::RpcController *,
                  const ::Kuser::RegisterRequest *,
                  ::Kuser::RegisterResponse *response,
                  ::google::protobuf::Closure *done) override
    {
        response->mutable_result()->set_errcode(0);
        response->mutable_result()->set_errmsg("");
        response->set_success(true);
        done->Run();
    }
};

} // namespace

int main(int argc, char **argv)
{
    if (!LoomApplication::Init(argc, argv))
    {
        return 2;
    }

    LoomProvider provider;
    provider.NotifyService(new TestUserService());

    std::signal(SIGINT, RequestStop);
    std::signal(SIGTERM, RequestStop);

    std::thread stop_watcher([&provider]() {
        while (stop_requested == 0)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        provider.Stop();
    });

    std::cout << "stage 4 provider server starting" << std::endl;
    provider.Run();
    stop_requested = 1;
    stop_watcher.join();
    return 0;
}
