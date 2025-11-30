#ifndef OMNIRENAMEIMPL_H
#define OMNIRENAMEIMPL_H

#include "../include/OmniRename.h"
#include <unordered_map>
#include <random>
#include <sstream>
#include <iomanip>
#include <fstream>

namespace OmniRename {

class OmniRenameEngine::Impl {
public:
    Impl();
    ~Impl();
    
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
    // 应用所有命名规则到文件名
    std::string apply_naming_rules(const std::string& original_name, const fs::path& original_path, int sequence_number) const;
    
    // 应用字符串编辑操作
    std::string apply_string_edits(const std::string& input) const;
    
    // 应用正则表达式替换
    std::string apply_regex_replace(const std::string& input) const;
    
    // 应用序列化命名
    std::string apply_serialize(const std::string& input, int sequence_number) const;
    
    // 应用随机命名
    std::string apply_randomize(const std::string& input) const;
    
    // 应用时间戳命名
    std::string apply_timestamp(const std::string& input, const fs::path& original_path) const;
    
    // 清洗文件名中的非法字符
    std::string clean_illegal_chars(const std::string& filename) const;
    
    // 检测文件名冲突并解决
    fs::path resolve_conflict(const fs::path& target_path) const;
    
    // 生成备份文件
    bool generate_backup(const std::vector<RenameResult>& results) const;
    
    // 从备份文件加载操作日志
    std::vector<RenameResult> load_backup(const std::string& backup_file) const;
    
    // 格式化时间戳
    std::string format_timestamp(const std::chrono::system_clock::time_point& time_point) const;
    
    // 生成随机字符串
    std::string generate_random_string() const;
    
    // 生成UUID
    std::string generate_uuid() const;
    
    // 辅助函数：首字母大写
    std::string to_title_case(const std::string& input) const;
    
    // 辅助函数：反转大小写
    std::string invert_case(const std::string& input) const;
    
    // 目标目录
    fs::path target_directory_;
    
    // 文件过滤条件
    FileFilter file_filter_;
    
    // 字符串编辑操作列表
    std::vector<StringEditOperation> string_edit_operations_;
    
    // 正则表达式替换操作（可选）
    std::optional<RegexReplaceOperation> regex_replace_operation_;
    
    // 序列化命名参数（可选）
    std::optional<SerializeParams> serialize_params_;
    
    // 随机命名参数（可选）
    std::optional<RandomizeParams> randomize_params_;
    
    // 时间戳命名参数（可选）
    std::optional<TimestampParams> timestamp_params_;
    
    // 操作选项
    OperationOptions operation_options_;
    
    // 随机数生成器
    mutable std::mt19937_64 random_generator_;
    
    // 最后一次操作的备份文件名
    std::string last_backup_file_;
};

} // namespace OmniRename

#endif // OMNIRENAMEIMPL_H