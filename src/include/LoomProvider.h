#ifndef LOOM_PROVIDER_H
#define LOOM_PROVIDER_H

#include <cstddef>
#include<google/protobuf/descriptor.h>
#include<google/protobuf/service.h>
#include<string>
#include<unordered_map>

class LoomProvider
{
public:
    LoomProvider() = default;
    ~LoomProvider();

    //接管service的所有权
    void NotifyService(google::protobuf::Service *service);

    //查询已注册服务
    google::protobuf::Service* FindService(const std::string& service_name) const;

    //查询服务方法
    const google::protobuf::MethodDescriptor* FindMethod(const std::string& service_name,const std::string& method_name) const;

private:
    struct ServiceInfo
    {
        google::protobuf::Service* service = nullptr;
        std::unordered_map<std::string, const google::protobuf::MethodDescriptor*> method_map;
    };

    std::unordered_map<std::string, ServiceInfo> service_map_;
};

#endif