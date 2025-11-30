#include "NamingRule.h"
#include <sstream>
#include <iomanip>
#include <random>
#include <array>
#include <cctype>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <algorithm>

#ifdef _WIN32
#include <rpc.h>
#pragma comment(lib, "Rpcrt4.lib")
#else
#include <uuid/uuid.h>
#endif

namespace fs = std::filesystem;

std::string NamingRule::generateCounter(int value, const CounterOptions& options) {
    std::ostringstream oss;
    oss << std::setw(options.padding) << std::setfill('0') << value;
    return oss.str();
}

std::string NamingRule::generateRandomString(const RandomOptions& options) {
    std::string charset;
    
    if (options.include_uppercase) {
        for (char c = 'A'; c <= 'Z'; ++c) {
            charset += c;
        }
    }
    
    if (options.include_lowercase) {
        for (char c = 'a'; c <= 'z'; ++c) {
            charset += c;
        }
    }
    
    if (options.include_digits) {
        for (char c = '0'; c <= '9'; ++c) {
            charset += c;
        }
    }
    
    if (options.include_symbols) {
        charset += "!@#$%^&*()_+-=[]{}|;:,.<>?";
    }
    
    if (charset.empty()) {
        return "";
    }
    
    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<> dist(0, charset.size() - 1);
    
    std::string result;
    result.reserve(options.length);
    
    for (size_t i = 0; i < options.length; ++i) {
        result += charset[dist(generator)];
    }
    
    return result;
}

std::string NamingRule::generateUUID() {
#ifdef _WIN32
    UUID uuid;
    UuidCreate(&uuid);
    
    RPC_CSTR uuid_str;
    UuidToStringA(&uuid, &uuid_str);
    
    std::string result(reinterpret_cast<char*>(uuid_str));
    RpcStringFreeA(&uuid_str);
    
    return result;
#else
    uuid_t uuid;
    uuid_generate(uuid);
    
    char uuid_str[37];
    uuid_unparse(uuid, uuid_str);
    
    return std::string(uuid_str);
#endif
}

std::string NamingRule::generateTimestamp(const fs::path& file_path, const TimestampOptions& options) {
    try {
        std::filesystem::file_time_type file_time;
        
        switch (options.time_type) {
            case TimestampOptions::TimeType::Created:
                file_time = std::filesystem::last_write_time(file_path);
                break;
            case TimestampOptions::TimeType::Modified:
                file_time = std::filesystem::last_write_time(file_path);
                break;
            case TimestampOptions::TimeType::Accessed:
                file_time = std::filesystem::last_write_time(file_path);
                break;
        }
        
        // 转换为系统时间
        auto sys_time = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            file_time - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
        
        std::time_t tt = std::chrono::system_clock::to_time_t(sys_time);
        std::tm tm = *std::localtime(&tt);
        
        std::ostringstream oss;
        oss << std::put_time(&tm, options.format.c_str());
        
        return oss.str();
    } catch (const std::filesystem::filesystem_error& e) {
        return "";
    }
}

std::string NamingRule::sanitizeFileName(const std::string& file_name) {
    std::string sanitized = file_name;
    
    // 替换操作系统禁止的字符
    const std::string illegal_chars = "<>:/\\|?*\"";
    for (char c : illegal_chars) {
        std::replace(sanitized.begin(), sanitized.end(), c, '_');
    }
    
    // 移除控制字符
    sanitized.erase(std::remove_if(sanitized.begin(), sanitized.end(), 
        [](unsigned char c) { return std::iscntrl(c); }), sanitized.end());
    
    // 确保文件名不为空
    if (sanitized.empty()) {
        sanitized = "unnamed";
    }
    
    return sanitized;
}
