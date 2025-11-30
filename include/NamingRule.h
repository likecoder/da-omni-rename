#pragma once

#include <filesystem>
#include <string>
#include <chrono>

namespace fs = std::filesystem;

class NamingRule {
public:
    struct CounterOptions {
        int start = 1;
        int step = 1;
        int padding = 4;
    };

    struct RandomOptions {
        size_t length = 8;
        bool include_uppercase = true;
        bool include_lowercase = true;
        bool include_digits = true;
        bool include_symbols = false;
    };

    struct TimestampOptions {
        std::string format; // 时间格式字符串，如 "%Y%m%d_%H%M%S"
        enum class TimeType {
            Created,
            Modified,
            Accessed
        } time_type = TimeType::Modified;
    };

    // 生成序列号
    static std::string generateCounter(int value, const CounterOptions& options);
    
    // 生成随机字符串
    static std::string generateRandomString(const RandomOptions& options);
    
    // 生成UUID
    static std::string generateUUID();
    
    // 从文件元数据生成时间戳字符串
    static std::string generateTimestamp(const fs::path& file_path, const TimestampOptions& options);
    
    // 清理文件名中的非法字符
    static std::string sanitizeFileName(const std::string& file_name);
};
