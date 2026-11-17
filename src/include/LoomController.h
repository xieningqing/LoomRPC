#ifndef LOOM_CONTROLLER_H
#define LOOM_CONTROLLER_H

#include "google/protobuf/stubs/callback.h"
#include <google/protobuf/service.h>
#include<string>

// 保存一次 RPC 调用的失败状态和错误文本。
// 当前阶段只实现状态管理，取消调用留给后续网络阶段。

class LoomController final: public google::protobuf::RpcController
{
public:
    LoomController();
    ~LoomController() override = default;

    // 清除上次调用遗留的错误状态码
    void Reset() override;

    // 返回当前调用
    bool Failed() const override;

    //返回最近一次setFail 设置错误的文本
    std::string ErrorText() const override;

    // 标记调用失败原因
    void SetFailed(const std::string &reason) override;

    //暂不实现取消机制
    void StartCancel() override;
    bool IsCanceled() const override;
    void NotifyOnCancel(google::protobuf::Closure *callback) override;

private:
    bool failed_;
    std::string error_text_;

};

#endif