#include "LoomConfig.h"

#include <cctype>
#include <fstream>
#include <string>

bool LoomConfig::LoadConfigFile(const std::string &config_file){
    // 无论本次加载是否成功，都不能让上一次配置继续生效。
    config_map_.clear();

    std::ifstream input(config_file);
    if(!input.is_open()){
        return false;
    }

    // 允许重新加载，避免旧配置残留
    std::string line;
    while(std::getline(input,line)){
        Trim(line);

        // 空行和整行注释不参与解析
        if(line.empty() || line[0] =='#'){
            continue;
        }

        const std::string::size_type separator = line.find('='); 
        if(separator == std::string::npos){
            return false;
        }

        std::string key = line.substr(0,separator);
        std::string value = line.substr(separator+1);

        Trim(key);
        Trim(value);

        if(key.empty()){
            return false;
        }
        config_map_[key] = value;
    }
    return true;
}

std::string LoomConfig::Load(const std::string &key) const
{
    const auto iterator = config_map_.find(key);
    if(iterator == config_map_.end()){
        return "";
    }

    return iterator->second;
}
// 去除前置和后置的空格
void LoomConfig::Trim(std::string &value){
    const auto is_space = [](char ch){
        return std::isspace(static_cast<unsigned char>(ch)) != 0;
    };

    auto begin = value.begin();
    while(begin != value.end() && is_space(*begin)){
        ++begin;
    }
    auto end = value.end();
    while(end != begin && is_space(*(end-1))){
        --end;
    }
    value.assign(begin,end);
}
