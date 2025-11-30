#pragma once

#include <string>
#include <vector>
#include <regex>
#include <filesystem>
#include <chrono>
#include <random>
#include <memory>

namespace fs = std::filesystem;

// 文件过滤条件结构体
struct FileFilter {
    std::vector<std::string> extensions;  // 允许的文件扩展名列表
    std::uintmax_t min_size = 0;           // 最小文件大小（字节）
    std::uintmax_t max_size = UINTMAX_MAX; // 最大文件大小（字节）
    bool include_readonly = false;           // 是否包含只读文件
    bool include_hidden = false;             // 是否包含隐藏文件
};

// 字符串编辑操作枚举
enum class StringEditOperation {
    Insert,   // 插入文本
    Delete,   // 删除字符
    Replace,  // 替换文本
    Trim,     // 修剪空格
    CaseConvert // 大小写转换
};

// 大小写转换模式枚举
enum class CaseMode {
    Upper,    // 全大写
    Lower,    // 全小写
    Title,    // 首字母大写
    Invert    // 反转大小写
};

// 序列化配置结构体
struct SerializationConfig {
    int start = 1;         // 起始值
    int increment = 1;     // 增量步长
    int padding = 0;       // 数字填充位宽
}; 

// 随机化命名配置结构体
struct RandomizationConfig {
    int length = 8;        // 随机字符串长度
    bool use_uuid = false; // 是否使用UUID
}; 

// 时间戳配置结构体
struct TimestampConfig {
    std::string format;    // 时间戳格式字符串
    enum class TimeType {
        Created,            // 创建时间
        Modified,           // 最后修改时间
        Accessed            // 最后访问时间
    } time_type = TimeType::Modified; // 时间类型
}; 

// 重命名操作历史记录项
struct RenameHistoryItem {
    fs::path original_path;    // 原始文件路径
    fs::path new_path;         // 新文件路径
};

// 冲突解决策略枚举
enum class ConflictResolutionStrategy {
    AutoRename,    // 自动重命名副本
    Skip,           // 跳过冲突文件
    Error           // 报错中断
};

// 主文件重命名器类
class FileRenamer {
public:
    FileRenamer();
    ~FileRenamer();

    // 设置目标目录
    void set_target_directory(const fs::path& directory);

    // 设置文件过滤条件
    void set_file_filter(const FileFilter& filter);

    // 添加字符串编辑操作
    void add_string_edit_operation(StringEditOperation op, const std::string& value, int position = 0);

    // 添加大小写转换操作
    void add_case_convert_operation(CaseMode mode);

    // 添加正则表达式替换操作
    void add_regex_replace_operation(const std::string& pattern, const std::string& replacement);

    // 设置序列化配置
    void set_serialization_config(const SerializationConfig& config);

    // 设置随机化命名配置
    void set_randomization_config(const RandomizationConfig& config);

    // 设置时间戳配置
    void set_timestamp_config(const TimestampConfig& config);

    // 设置冲突解决策略
    void set_conflict_resolution_strategy(ConflictResolutionStrategy strategy);

    // 扫描目标目录并过滤文件
    std::vector<fs::path> scan_and_filter_files();

    // 预演重命名操作（生成变更对照表）
    std::vector<std::pair<fs::path, fs::path>> preview_rename();

    // 执行重命名操作
    bool execute_rename();

    // 撤销上一次重命名操作
    bool undo_rename();

    // 导出重命名操作日志
    bool export_log(const fs::path& log_path);

    // 导出撤销脚本
    bool export_undo_script(const fs::path& script_path);

    // 获取文件过滤条件
    FileFilter get_file_filter() const { return file_filter_; }

    // 获取时间戳配置
    TimestampConfig get_timestamp_config() const { return timestamp_config_; }

private:
    // 检查文件名是否包含非法字符
    bool contains_illegal_chars(const std::string& filename);

    // 清洗文件名中的非法字符
    std::string clean_filename(const std::string& filename);

    // 解决文件名冲突
    fs::path resolve_conflict(const fs::path& target_path);

    // 应用所有重命名规则到文件名
    std::string apply_rename_rules(const std::string& original_filename, int index = 0);

    // 字符串编辑操作实现
    std::string insert_text(const std::string& str, const std::string& text, int position);
    std::string delete_chars(const std::string& str, int start, int count);
    std::string replace_text(const std::string& str, const std::string& old_text, const std::string& new_text, bool replace_all = true);
    std::string trim_text(const std::string& str);

    // 大小写转换操作实现
    std::string convert_case(const std::string& str, CaseMode mode);

    // 正则表达式替换操作实现
    std::string regex_replace(const std::string& str, const std::regex& pattern, const std::string& replacement);

    // 生成序列化字符串
    std::string generate_serial_number(int index);

    // 生成随机字符串
    std::string generate_random_string(int length);

    // 生成UUID字符串
    std::string generate_uuid();

    // 生成时间戳字符串
    std::string generate_timestamp(const fs::path& file_path);

    // 检查文件属性是否符合过滤条件
    bool check_file_attributes(const fs::path& file_path);

private:
    fs::path target_directory_;                                      // 目标目录
    FileFilter file_filter_;                                          // 文件过滤条件
    std::vector<std::tuple<StringEditOperation, std::string, int>> string_edit_operations_; // 字符串编辑操作列表
    std::vector<CaseMode> case_convert_operations_;                // 大小写转换操作列表
    std::vector<std::tuple<std::regex, std::string>> regex_replace_operations_; // 正则表达式替换操作列表
    SerializationConfig serialization_config_;                        // 序列化配置
    RandomizationConfig randomization_config_;                        // 随机化命名配置
    TimestampConfig timestamp_config_;                                // 时间戳配置
    ConflictResolutionStrategy conflict_strategy_;                    // 冲突解决策略
    std::vector<RenameHistoryItem> rename_history_;                  // 重命名操作历史记录
    std::mt19937 random_engine_;                                      // 随机数生成引擎
};
