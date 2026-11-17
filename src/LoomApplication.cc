#include "LoomApplication.h"

#include <cstddef>
#include<cstdlib>
#include<iostream>
#include <mutex>
#include<string>

LoomConfig LoomApplication::config_;
LoomApplication *LoomApplication::application_ = nullptr;
std::mutex LoomApplication::mutex_;

bool LoomApplication::Init(int argc, char **argv)
{
    if(argc <= 0 || argv == nullptr){
        std::cerr << "invalid command line arguments" << std::endl;
        return false;
    }

    std::string config_file;

    for(int i = 1;i < argc;i++){
        const std::string argument(argv[i]);

        if(argument != "-i"){
            std::cerr << "unknown argument: " << argument << std::endl;
            std::cerr << "usage: " << argv[0] << " -i <config-file>"
                      << std::endl;
            return false;
        }
        if (i + 1 >= argc)
        {
            std::cerr << "missing value after -i" << std::endl;
            return false;
        }

        if (!config_file.empty())
        {
            std::cerr << "duplicate -i argument" << std::endl;
            return false;
        }

        config_file = argv[++i];
    }
    
    if(config_file.empty()){
        std::cerr << "usage: " << argv[0] << " -i <config-file>"
                  << std::endl;
        return false;
    }

    //创建
    GetInstance();

    if(!config_.LoadConfigFile(config_file)){
        std::cerr << "failed to load config file: "
        << config_file << std::endl;
        return false;
    }
    return true;
}

LoomApplication &LoomApplication::GetInstance()
{
    std::lock_guard<std::mutex> lock(mutex_);

    if(application_ == nullptr){
        application_ = new LoomApplication();
        std::atexit(&LoomApplication::DeleteInstance);
    }

    return *application_;
}

LoomConfig &LoomApplication::GetConfig()
{
    return config_;
}

void LoomApplication::DeleteInstance()
{
    std::lock_guard<std::mutex> lock(mutex_);

    delete application_;
    application_ = nullptr;
}
