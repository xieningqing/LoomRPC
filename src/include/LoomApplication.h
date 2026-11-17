#ifndef LOOM_APPLICATION_H
#define LOOM_APPLICATION_H

#include "LoomConfig.h"
#include <mutex>

class LoomApplication
{
public:
     // 期望命令格式：program -i path/to/config.conf。
    // 初始化失败返回 false，由 main 决定退出码。
    static bool Init(int argc,char **argv);

     // 提供全局应用对象，兼容后续 LoomApplication::GetInstance() 调用方式
     static LoomApplication &GetInstance();

     // 返回已经加载的全局配置
     static LoomConfig &GetConfig();

     // 释放实例对象
     static void DeleteInstance();

private:
    LoomApplication() = default;
    ~LoomApplication() = default;
    
    LoomApplication(const LoomApplication &) = delete;
    LoomApplication &operator=(const LoomApplication&) = delete;

    static LoomConfig config_;
    static LoomApplication *application_;
    static std::mutex mutex_;
};

#endif
