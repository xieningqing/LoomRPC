#ifndef LOOM_LOGGER_H
#define LOOM_LOGGER_H

#include<glog/logging.h>
#include<string>


// glog 的生命周期包装器。
// 一个进程只应创建一个 LoomLogger 实例，避免重复初始化和关闭 glog。
class LoomLogger final
{
public:
    explicit LoomLogger(const char *argv0)
    {
        google::InitGoogleLogging(argv0);

        // 阶段2直接输出到终端
        FLAGS_logtostderr = true;
        FLAGS_colorlogtostderr = true;
    }

    ~LoomLogger()
    {
        google::ShutdownGoogleLogging();
    }

    static void Info(const std::string &message)
    {
        LOG(INFO) << message;
    }

    static void Warning(const std::string &message)
    {
        LOG(WARNING) << message;
    }

    static void Error(const std::string &message)
    {
        LOG(ERROR) << message;
    }

    // 保留 Krpc 中的命名习惯，方便后续源码对照。
    static void ERROR(const std::string &message)
    {
        Error(message);
    }

    static void Fatal(const std::string &message)
    {
        LOG(FATAL) << message;
    }

private:
    LoomLogger(const LoomLogger &) = delete;
    LoomLogger &operator=(const LoomLogger &) = delete;

};

#endif