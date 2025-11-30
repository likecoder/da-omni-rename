#pragma once

#include <string>
#include <vector>
#include <regex>

class StringEditor {
public:
    // 在指定位置插入文本
    static std::string insert(const std::string& str, const std::string& text, size_t position);
    
    // 在开头插入文本
    static std::string insertPrefix(const std::string& str, const std::string& prefix);
    
    // 在结尾插入文本
    static std::string insertSuffix(const std::string& str, const std::string& suffix);
    
    // 删除指定范围的字符
    static std::string erase(const std::string& str, size_t start, size_t length);
    
    // 删除指定字符集合中的所有字符
    static std::string removeCharacters(const std::string& str, const std::string& chars_to_remove);
    
    // 替换所有匹配的字符串
    static std::string replaceAll(const std::string& str, const std::string& from, const std::string& to);
    
    // 替换第一个匹配的字符串
    static std::string replaceFirst(const std::string& str, const std::string& from, const std::string& to);
    
    // 使用正则表达式替换
    static std::string replaceRegex(const std::string& str, const std::regex& regex, const std::string& replacement);
    
    // 修剪首尾空格和不可见字符
    static std::string trim(const std::string& str);
    
    // 转换为全大写
    static std::string toUpperCase(const std::string& str);
    
    // 转换为全小写
    static std::string toLowerCase(const std::string& str);
    
    // 首字母大写
    static std::string toTitleCase(const std::string& str);
    
    // 反转大小写
    static std::string swapCase(const std::string& str);
};
