#ifndef LOOM_CHANNEL_H
#define LOOM_CHANNEL_H

#include <google/protobuf/service.h>
class LoomChannel final : public google::protobuf::RpcChannel
{
public:
    LoomChannel() = default;
    ~LoomChannel() override = default;

    LoomChannel(const LoomChannel &) = delete;
    LoomChannel &operator=(const LoomChannel &) = delete;

    void CallMethod(
        const google::protobuf::MethodDescriptor *method,
        google::protobuf::RpcController *controller,
        const google::protobuf::Message *request,
        google::protobuf::Message *response,
        google::protobuf::Closure *done) override;
};

#endif