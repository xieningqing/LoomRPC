#include "LoomController.h"
#include "google/protobuf/stubs/callback.h"

LoomController::LoomController():failed_(false){}


void LoomController::Reset()
{
    failed_ = false;
    error_text_.clear();
}

bool LoomController::Failed() const
{
    return failed_;
}

std::string LoomController::ErrorText() const
{
    return error_text_;
}

void LoomController::SetFailed(const std::string &reason)
{
    failed_ = true;
    error_text_ = reason;
}

void LoomController::StartCancel()
{
    // 阶段二没有异步调用和网络连接，因此当前没有可取消的任务。
}

bool LoomController::IsCanceled() const
{
    return false;
}

void LoomController::NotifyOnCancel(google::protobuf::Closure * callback)
{
    // 取消回到机制有待实现
    (void)callback;
}

