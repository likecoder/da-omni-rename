#ifndef OMNIRENAME_H
#define OMNIRENAME_H

#include <string>
#include <vector>
#include <filesystem>
#include <regex>
#include <chrono>
#include <optional>
#include <functional>

namespace OmniRename {

namespace fs = std::filesystem;

// 文件过滤条件结构体
struct FileFilter {
    std::vector<std::string> extensions;  // 允许的扩展名列表（如".txt", ".jpg"）
    std::optional<std::uintmax_t> min_size;  // 最小文件大小（字节）
    std::optional<std::uintmax_t> max_size;  // 最大文件大小（字节）
    bool include_hidden = false;  // 是否包含隐藏文件
    bool include_readonly = true;  // 是否包含只读文件
};

// 字符串编辑操作类型
enum class StringEditType {
    INSERT,    // 插入文本
    DELETE,    // 删除字符
    REPLACE,   // 替换文本
    TRIM,      // 修剪空格
    CASE_CONVERT  // 大小写转换
};

// 大小写转换类型
enum class CaseConvertType {
    UPPER,     // 全大写
    LOWER,     // 全小写
    TITLE,     // 首字母大写
    INVERT     // 反转大小写
};

// 字符串编辑操作结构体
struct StringEditOperation {
    StringEditType type;
    
    // 插入操作参数
    std::string insert_text;  // 要插入的文本
    std::optional<size_t> insert_position;  // 插入位置（std::nullopt表示尾部）
    
    // 删除操作参数
    std::optional<size_t> delete_start;  // 删除起始位置（std::nullopt表示从0开始）
    std::optional<size_t> delete_count;  // 删除字符数（std::nullopt表示删除到末尾）
    std::vector<char> delete_chars;  // 要删除的字符集合
    
    // 替换操作参数
    std::string replace_old;  // 要替换的旧文本
    std::string replace_new;  // 替换后的新文本
    bool replace_first_only = false;  // 是否只替换第一个匹配项
    
    // 大小写转换参数
    CaseConvertType case_type;  // 大小写转换类型
};

// 正则表达式替换操作结构体
struct RegexReplaceOperation {
    std::regex pattern;  // 正则表达式模式
    std::string replacement;  // 替换字符串（支持捕获组$1, $2等）
};

// 序列化命名参数
struct SerializeParams {
    int start = 1;  // 起始编号
    int step = 1;  // 增量步长
    int pad_width = 0;  // 数字填充宽度（0表示不填充）
    char pad_char = '0';  // 填充字符
    std::string prefix;  // 序列号前缀
    std::string suffix;  // 序列号后缀
};

// 随机命名参数
struct RandomizeParams {
    enum class Type {
        STRING,  // 随机字符串
        UUID     // UUID
    }; 
    
    Type type = Type::STRING;  // 随机命名类型
    int length = 8;  // 随机字符串长度（仅当type为STRING时有效）
    bool include_uppercase = true;  // 是否包含大写字母
    bool include_lowercase = true;  // 是否包含小写字母
    bool include_numbers = true;  // 是否包含数字
    bool include_symbols = false;  // 是否包含特殊字符
};

// 时间戳命名参数
struct TimestampParams {
    enum class Source {
        CREATION,  // 文件创建时间
        MODIFICATION,  // 文件修改时间
        ACCESS  // 文件访问时间
    }; 
    
    Source source = Source::MODIFICATION;  // 时间源
    std::string format;  // 时间戳格式字符串
}; 

// 冲突解决策略
enum class ConflictResolution {
    AUTO_RENAME,  // 自动重命名副本（如"file (1).txt"）
    SKIP,          // 跳过冲突文件
    ABORT,         // 报错并中断操作
    OVERWRITE      // 覆盖现有文件（不推荐）
};

// 操作选项
struct OperationOptions {
    bool preview_only = false;  // 是否仅预览操作，不实际修改文件
    ConflictResolution conflict_resolution = ConflictResolution::AUTO_RENAME;  // 冲突解决策略
    bool create_backup = true;  // 是否创建操作日志用于撤销
    std::string backup_file;  // 备份文件名（自动生成如果为空）
}; 

// 重命名操作结果
struct RenameResult {
    fs::path original_path;  // 原始文件路径
    fs::path new_path;  // 新文件路径
    bool success = false;  // 操作是否成功
    std::string error_message;  // 错误信息（如果操作失败）
}; 

// 主要的OmniRename类
class OmniRenameEngine {
public:
    OmniRenameEngine();
    ~OmniRenameEngine();
    
    // 设置目标目录
    void set_target_directory(const fs::path& directory);
    
    // 设置文件过滤条件
    void set_file_filter(const FileFilter& filter);
    
    // 添加字符串编辑操作
    void add_string_edit_operation(const StringEditOperation& operation);
    
    // 设置正则表达式替换操作
    void set_regex_replace_operation(const RegexReplaceOperation& operation);
    
    // 设置序列化命名参数
    void set_serialize_params(const SerializeParams& params);
    
    // 设置随机命名参数
    void set_randomize_params(const RandomizeParams& params);
    
    // 设置时间戳命名参数
    void set_timestamp_params(const TimestampParams& params);
    
    // 设置操作选项
    void set_operation_options(const OperationOptions& options);
    
    // 执行重命名操作
    std::vector<RenameResult> execute();
    
    // 撤销最后一次操作
    bool undo(const std::string& backup_file = "");
    
    // 扫描目标目录并返回符合条件的文件列表
    std::vector<fs::path> scan_files() const;
    
private:
    // 内部实现类
    class Impl;
    Impl* pImpl;  // PIMPL idiom
};

} // namespace OmniRename

#endif // OMNIRENAME_H