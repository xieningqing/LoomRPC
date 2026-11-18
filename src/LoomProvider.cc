#include "LoomProvider.h"
#include "LoomApplication.h"
#include "google/protobuf/descriptor.h"
#include "google/protobuf/service.h"

#include <cstddef>
#include<iostream>
#include<memory>
#include <ostream>
#include<utility>


LoomProvider::~LoomProvider()
{
     // NotifyService 转移了服务对象的所有权，因此 Provider 负责释放它们。
     for(auto &entry:service_map_){
        delete entry.second.service;
        entry.second.service = nullptr;
     }
}

void LoomProvider::NotifyService(google::protobuf::Service* service)
{
    if(service == nullptr)
    {
        std::cerr <<"cannot register a null service" << std::endl;
        return;
    }
     // 防止同一个对象被重复注册后在析构时 double delete。
     for(const auto &entry: service_map_)
     {
        if(entry.second.service == service){
            std::cerr <<"service object is already registered " << std::endl;
            return;
        }
     }
     // 注册过程中如果发生异常，unique_ptr 会自动释放 service。
     std::unique_ptr<google::protobuf::Service> owned_service(service);

     const google::protobuf::ServiceDescriptor* descrptor = service->GetDescriptor();

     if(descrptor == nullptr || descrptor->name().empty()){
        std::cerr << "service descriptor is invalid " << std::endl;
        return;
     }

     const std::string service_name = descrptor->name();

    // 同名服务不能覆盖已有注册，避免旧服务指针失效
    if(service_map_.find(service_name) != service_map_.end())
    {
        std::cerr << "service already registered:" << service_name << std::endl;
        return;
    }

    ServiceInfo service_info;

    service_info.service = owned_service.get();

    std::cout << "service_name=" << service_name << std::endl;

    for(int index = 0;index < descrptor->method_count();index++){
        const google::protobuf::MethodDescriptor *method = descrptor->method(index);

        if(method == nullptr){
            continue;
        }

        service_info.method_map.emplace(method->name(),method);

        std::cout << "method_name = " << method->name() << std::endl;
    }

    service_map_.emplace(service_name,std::move(service_info));
    // 注册表已经接管 service，避免 unique_ptr 在函数结束时释放它。
    owned_service.release();
}

google::protobuf::Service *LoomProvider::FindService(const std::string &service_name)const
{
    const auto iterator = service_map_.find(service_name);
    if(iterator == service_map_.end()){
        return nullptr;
    }
    return iterator->second.service;
}

const google::protobuf::MethodDescriptor* LoomProvider::FindMethod(const std::string &service_name,const std::string &method_name)  const
{
    const auto service_iterator = service_map_.find(service_name);
    if(service_iterator == service_map_.end())
    {
        return nullptr;
    }

    const auto method_iterator = service_iterator->second.method_map.find(method_name);
    if(method_iterator == service_iterator->second.method_map.end()){
        return nullptr;
    }

    return method_iterator->second;
}
