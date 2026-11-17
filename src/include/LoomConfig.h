#ifndef LOOM_CONFIG_H
#define LOOM_CONFIG_H

#include <string>
#include <unordered_map>

class LoomConfig
{
public:
    // 成功返回 true；文件不存在或存在非法配置行时返回 false。
    bool LoadConfigFile(const std::string &config_file);

    // 查找配置项
    std::string Load(const std::string &key) const;

private:
    static void Trim(std::string& value);

    std::unordered_map<std::string, std::string> config_map_;
};


#endif
