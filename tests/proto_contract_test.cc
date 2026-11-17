// 阶段 1 的验收只检查 Protobuf 契约和生成类型，不涉及 RPC 网络实现。
#include <iostream>

#include <google/protobuf/descriptor.h>

#include "rpc_header.pb.h"
#include "user.pb.h"

namespace
{

// 验证 RPC 元数据可以在客户端和服务端之间完整往返。
bool CheckRpcHeader()
{
    Loom::LoomRpcHeader header;
    header.set_service_name("UserServiceRpc");
    header.set_method_name("Login");
    header.set_args_size(64);

    std::string bytes;
    if (!header.SerializeToString(&bytes))
    {
        std::cerr << "failed to serialize RpcHeader" << std::endl;
        return false;
    }

    Loom::LoomRpcHeader parsed;
    if (!parsed.ParseFromString(bytes))
    {
        std::cerr << "failed to parse RpcHeader" << std::endl;
        return false;
    }

    return parsed.service_name() == "UserServiceRpc" &&
           parsed.method_name() == "Login" &&
           parsed.args_size() == 64;
}

// 确认 protoc 生成了服务基类、Stub，以及两个方法的描述符。
bool CheckUserService()
{
    const google::protobuf::ServiceDescriptor *service =
        Kuser::UserServiceRpc::descriptor();

    if (service == nullptr || service->name() != "UserServiceRpc")
    {
        std::cerr << "unexpected service descriptor" << std::endl;
        return false;
    }

    if (service->method_count() != 2)
    {
        std::cerr << "UserServiceRpc must contain exactly 2 methods"
                  << std::endl;
        return false;
    }

    const google::protobuf::MethodDescriptor *login = service->method(0);
    const google::protobuf::MethodDescriptor *reg = service->method(1);

    return login->name() == "Login" &&
           login->input_type()->full_name() == "Kuser.LoginRequest" &&
           login->output_type()->full_name() == "Kuser.LoginResponse" &&
           reg->name() == "Register" &&
           reg->input_type()->full_name() == "Kuser.RegisterRequest" &&
           reg->output_type()->full_name() == "Kuser.RegisterResponse";
}

// 验证嵌套消息和布尔字段也能正常往返。
bool CheckLoginResponse()
{
    Kuser::LoginResponse response;
    response.mutable_result()->set_errcode(0);
    response.mutable_result()->set_errmsg("");
    response.set_success(true);

    std::string bytes;
    if (!response.SerializeToString(&bytes))
    {
        std::cerr << "failed to serialize LoginResponse" << std::endl;
        return false;
    }

    Kuser::LoginResponse parsed;
    if (!parsed.ParseFromString(bytes))
    {
        std::cerr << "failed to parse LoginResponse" << std::endl;
        return false;
    }

    return parsed.result().errcode() == 0 &&
           parsed.result().errmsg().empty() &&
           parsed.success();
}

} // namespace

int main()
{
    if (!CheckRpcHeader() || !CheckUserService() || !CheckLoginResponse())
    {
        return 1;
    }

    std::cout << "stage 1 proto contract passed" << std::endl;
    return 0;
}
