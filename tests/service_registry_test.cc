// 阶段 3 验收：验证服务描述符注册和方法索引，不启动网络服务。
#include <iostream>

#include <google/protobuf/service.h>

#include "LoomProvider.h"
#include "user.pb.h"

namespace
{

// 生成的 Service 基类构造函数受保护；用一个最小派生类提供可注册实例。
class TestUserService final : public Kuser::UserServiceRpc
{
public:
    void Login(::google::protobuf::RpcController *,
               const ::Kuser::LoginRequest *,
               ::Kuser::LoginResponse *,
               ::google::protobuf::Closure *) override
    {
    }

    void Register(::google::protobuf::RpcController *,
                  const ::Kuser::RegisterRequest *,
                  ::Kuser::RegisterResponse *,
                  ::google::protobuf::Closure *) override
    {
    }
};

bool CheckServiceRegistry()
{
    LoomProvider provider;
    TestUserService *service = new TestUserService();

    provider.NotifyService(service);

    if (provider.FindService("UserServiceRpc") != service)
    {
        std::cerr << "UserServiceRpc was not registered" << std::endl;
        return false;
    }

    const google::protobuf::MethodDescriptor *login =
        provider.FindMethod("UserServiceRpc", "Login");
    const google::protobuf::MethodDescriptor *reg =
        provider.FindMethod("UserServiceRpc", "Register");

    if (login == nullptr || reg == nullptr)
    {
        std::cerr << "registered methods are missing" << std::endl;
        return false;
    }

    if (login->input_type()->full_name() != "Kuser.LoginRequest" ||
        login->output_type()->full_name() != "Kuser.LoginResponse")
    {
        std::cerr << "Login descriptor types are incorrect" << std::endl;
        return false;
    }

    if (reg->input_type()->full_name() != "Kuser.RegisterRequest" ||
        reg->output_type()->full_name() != "Kuser.RegisterResponse")
    {
        std::cerr << "Register descriptor types are incorrect" << std::endl;
        return false;
    }

    if (provider.FindService("MissingService") != nullptr ||
        provider.FindMethod("UserServiceRpc", "MissingMethod") != nullptr ||
        provider.FindMethod("MissingService", "Login") != nullptr)
    {
        std::cerr << "unknown service or method unexpectedly resolved"
                  << std::endl;
        return false;
    }

    return true;
}

} // namespace

int main()
{
    if (!CheckServiceRegistry())
    {
        return 1;
    }

    std::cout << "stage 3 service registry passed" << std::endl;
    return 0;
}
