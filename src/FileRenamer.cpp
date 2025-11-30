#include "FileRenamer.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <windows.h>

FileRenamer::FileRenamer() : random_engine_(std::random_device{}()) {
    // 初始化默认值
    conflict_strategy_ = ConflictResolutionStrategy::AutoRename;
}

FileRenamer::~FileRenamer() {
}

void FileRenamer::set_target_directory(const fs::path& directory) {
    target_directory_ = directory;
}

void FileRenamer::set_file_filter(const FileFilter& filter) {
    file_filter_ = filter;
}

void FileRenamer::add_string_edit_operation(StringEditOperation op, const std::string& value, int position) {
    string_edit_operations_.emplace_back(op, value, position);
}

void FileRenamer::add_case_convert_operation(CaseMode mode) {
    case_convert_operations_.push_back(mode);
}

void FileRenamer::add_regex_replace_operation(const std::string& pattern, const std::string& replacement) {
    regex_replace_operations_.emplace_back(std::regex(pattern), replacement);
}

void FileRenamer::set_serialization_config(const SerializationConfig& config) {
    serialization_config_ = config;
}

void FileRenamer::set_randomization_config(const RandomizationConfig& config) {
    randomization_config_ = config;
}

void FileRenamer::set_timestamp_config(const TimestampConfig& config) {
    timestamp_config_ = config;
}

void FileRenamer::set_conflict_resolution_strategy(ConflictResolutionStrategy strategy) {
    conflict_strategy_ = strategy;
}

std::vector<fs::path> FileRenamer::scan_and_filter_files() {
    std::vector<fs::path> filtered_files;

    if (!fs::exists(target_directory_) || !fs::is_directory(target_directory_)) {
        std::cerr << "目标目录不存在或不是一个目录" << std::endl;
        return filtered_files;
    }

    // 递归遍历目录
    for (const auto& entry : fs::recursive_directory_iterator(target_directory_)) {
        if (entry.is_regular_file()) {
            const fs::path& file_path = entry.path();
            bool pass_filter = true;

            // 检查文件扩展名
            if (!file_filter_.extensions.empty()) {
                std::string extension = file_path.extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

                bool found = false;
                for (const auto& allowed_ext : file_filter_.extensions) {
                    std::string lower_allowed = allowed_ext;
                    std::transform(lower_allowed.begin(), lower_allowed.end(), lower_allowed.begin(), ::tolower);

                    if (extension == lower_allowed) {
                        found = true;
                        break;
                    }
                }

                if (!found) {
                    pass_filter = false;
                }
            }

            // 检查文件大小
            std::uintmax_t file_size = fs::file_size(file_path);
            if (file_size < file_filter_.min_size || file_size > file_filter_.max_size) {
                pass_filter = false;
            }

            // 检查文件属性
            if (!check_file_attributes(file_path)) {
                pass_filter = false;
            }

            if (pass_filter) {
                filtered_files.push_back(file_path);
            }
        }
    }

    return filtered_files;
}

std::vector<std::pair<fs::path, fs::path>> FileRenamer::preview_rename() {
    std::vector<std::pair<fs::path, fs::path>> preview_list;
    std::vector<fs::path> target_files = scan_and_filter_files();

    for (int i = 0; i < target_files.size(); ++i) {
        const fs::path& original_path = target_files[i];
        std::string original_filename = original_path.filename().string();

        // 应用所有重命名规则
        std::string new_filename = apply_rename_rules(original_filename, i);

        // 清洗文件名中的非法字符
        new_filename = clean_filename(new_filename);

        // 构建新的文件路径
        fs::path new_path = original_path.parent_path() / new_filename;

        // 检查是否需要创建新目录
        if (new_path.has_parent_path() && !fs::exists(new_path.parent_path())) {
            // 在预览模式下，我们只是模拟创建目录
        }

        // 解决文件名冲突
        new_path = resolve_conflict(new_path);

        preview_list.emplace_back(original_path, new_path);
    }

    return preview_list;
}

bool FileRenamer::execute_rename() {
    std::vector<std::pair<fs::path, fs::path>> preview_list = preview_rename();
    std::vector<RenameHistoryItem> current_history;

    for (const auto& pair : preview_list) {
        const fs::path& original_path = pair.first;
        const fs::path& new_path = pair.second;

        try {
            // 创建新目录（如果需要）
            if (new_path.has_parent_path() && !fs::exists(new_path.parent_path())) {
                fs::create_directories(new_path.parent_path());
            }

            // 执行重命名操作
            fs::rename(original_path, new_path);

            // 记录到当前历史
            current_history.push_back({original_path, new_path});
        } catch (const fs::filesystem_error& e) {
            std::cerr << "重命名文件失败: " << e.what() << std::endl;

            // 根据冲突解决策略处理错误
            if (conflict_strategy_ == ConflictResolutionStrategy::Error) {
                // 撤销已执行的重命名操作
                undo_rename();
                return false;
            } else if (conflict_strategy_ == ConflictResolutionStrategy::Skip) {
                // 跳过当前文件，继续处理下一个
                continue;
            }
        }
    }

    // 将当前历史添加到总历史记录中
    rename_history_.insert(rename_history_.end(), current_history.begin(), current_history.end());

    return true;
}

bool FileRenamer::undo_rename() {
    if (rename_history_.empty()) {
        std::cerr << "没有可撤销的重命名操作" << std::endl;
        return false;
    }

    // 反向遍历历史记录，撤销所有操作
    for (auto it = rename_history_.rbegin(); it != rename_history_.rend(); ++it) {
        const fs::path& original_path = it->original_path;
        const fs::path& new_path = it->new_path;

        try {
            // 确保原始路径的父目录存在
            if (original_path.has_parent_path() && !fs::exists(original_path.parent_path())) {
                fs::create_directories(original_path.parent_path());
            }

            // 撤销重命名操作
            fs::rename(new_path, original_path);

            // 如果新路径的父目录现在为空，删除它
            if (fs::exists(new_path.parent_path()) && fs::is_empty(new_path.parent_path())) {
                fs::remove(new_path.parent_path());
            }
        } catch (const fs::filesystem_error& e) {
            std::cerr << "撤销重命名操作失败: " << e.what() << std::endl;
            return false;
        }
    }

    // 清空历史记录
    rename_history_.clear();

    return true;
}

bool FileRenamer::export_log(const fs::path& log_path) {
    std::ofstream log_file(log_path);
    if (!log_file.is_open()) {
        std::cerr << "无法打开日志文件: " << log_path << std::endl;
        return false;
    }

    // 写入日志头部
    log_file << "批量文件重命名操作日志" << std::endl;
    log_file << "生成时间: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << std::endl;
    log_file << "目标目录: " << target_directory_ << std::endl;
    log_file << std::endl;

    // 写入操作历史
    log_file << "操作历史记录:" << std::endl;
    log_file << "序号\t原始路径\t\t\t新路径" << std::endl;
    log_file << "----------------------------------------------------------------------" << std::endl;

    for (int i = 0; i < rename_history_.size(); ++i) {
        const RenameHistoryItem& item = rename_history_[i];
        log_file << i + 1 << "\t" << item.original_path << "\t" << item.new_path << std::endl;
    }

    log_file.close();
    return true;
}

bool FileRenamer::export_undo_script(const fs::path& script_path) {
    std::ofstream script_file(script_path);
    if (!script_file.is_open()) {
        std::cerr << "无法打开撤销脚本文件: " << script_path << std::endl;
        return false;
    }

    // 写入脚本头部
    script_file << "@echo off" << std::endl;
    script_file << "REM 批量文件重命名撤销脚本" << std::endl;
    script_file << "REM 生成时间: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << std::endl;
    script_file << std::endl;

    // 写入撤销命令
    for (auto it = rename_history_.rbegin(); it != rename_history_.rend(); ++it) {
        const fs::path& original_path = it->original_path;
        const fs::path& new_path = it->new_path;

        // 确保原始路径的父目录存在
        script_file << "if not exist \"" << original_path.parent_path() << "\" mkdir \"" << original_path.parent_path() << "\"" << std::endl;

        // 撤销重命名操作
        script_file << "ren \"" << new_path << "\" \"" << original_path.filename() << "\"" << std::endl;

        // 如果新路径的父目录现在为空，删除它
        script_file << "if exist \"" << new_path.parent_path() << "\" (" << std::endl;
        script_file << "    rmdir \"" << new_path.parent_path() << "\"" << std::endl;
        script_file << ")" << std::endl;
    }

    script_file.close();
    return true;
}

bool FileRenamer::check_file_attributes(const fs::path& file_path) {
    try {
        fs::file_status status = fs::status(file_path);

        // 检查是否为只读文件
        if ((status.permissions() & fs::perms::owner_read) != fs::perms::none && !file_filter_.include_readonly) {
            return false;
        }

        // 检查是否为隐藏文件
        // 在Windows上，隐藏文件的属性是FILE_ATTRIBUTE_HIDDEN
        // 在Linux上，隐藏文件的名称以点开头
        #ifdef _WIN32
        DWORD attrs = GetFileAttributesW(file_path.wstring().c_str());
        if ((attrs & FILE_ATTRIBUTE_HIDDEN) && !file_filter_.include_hidden) {
            return false;
        }
        #else
        if (file_path.filename().string().starts_with(".") && !file_filter_.include_hidden) {
            return false;
        }
        #endif

        return true;
    } catch (const fs::filesystem_error& e) {
        std::cerr << "检查文件属性失败: " << e.what() << std::endl;
        return false;
    }
}

// 删除指定位置的字符
std::string FileRenamer::delete_chars(const std::string& str, int start, int count) {
    std::string result = str;
    if (start >= 0 && start < static_cast<int>(result.size())) {
        int end = start + count;
        if (end > static_cast<int>(result.size())) {
            end = static_cast<int>(result.size());
        }
        result.erase(start, end - start);
    }
    return result;
}

// 替换文本
std::string FileRenamer::replace_text(const std::string& str, const std::string& old_text, const std::string& new_text, bool replace_all) {
    std::string result = str;
    size_t pos = 0;

    while ((pos = result.find(old_text, pos)) != std::string::npos) {
        result.replace(pos, old_text.length(), new_text);
        if (!replace_all) {
            break;
        }
        pos += new_text.length();
    }

    return result;
}

// 修剪文本中的空白字符
std::string FileRenamer::trim_text(const std::string& str) {
    std::string result = str;
    // 修剪前导空白字符
    size_t start = result.find_first_not_of(" \t\n\r");
    if (start != std::string::npos) {
        result = result.substr(start);
    } else {
        // 所有字符都是空白字符
        return "";
    }

    // 修剪尾随空白字符
    size_t end = result.find_last_not_of(" \t\n\r");
    if (end != std::string::npos) {
        result = result.substr(0, end + 1);
    }

    return result;
}

// 转换文本大小写
std::string FileRenamer::convert_case(const std::string& str, CaseMode mode) {
    std::string result = str;

    switch (mode) {
        case CaseMode::Upper:
            std::transform(result.begin(), result.end(), result.begin(), ::toupper);
            break;
        case CaseMode::Lower:
            std::transform(result.begin(), result.end(), result.begin(), ::tolower);
            break;
        case CaseMode::Title:
            if (!result.empty()) {
                result[0] = ::toupper(result[0]);
                for (size_t i = 1; i < result.size(); ++i) {
                    if (std::isspace(result[i - 1])) {
                        result[i] = ::toupper(result[i]);
                    } else {
                        result[i] = ::tolower(result[i]);
                    }
                }
            }
            break;
        case CaseMode::Invert:
            // 反转大小写
            for (char& c : result) {
                if (std::isupper(c)) {
                    c = std::tolower(c);
                } else if (std::islower(c)) {
                    c = std::toupper(c);
                }
            }
            break;
        default:
            // 不改变大小写
            break;
    }

    return result;
}

// 插入文本
std::string FileRenamer::insert_text(const std::string& str, const std::string& text, int position) {
    std::string result = str;
    if (position >= 0 && position <= static_cast<int>(result.size())) {
        result.insert(position, text);
    }
    return result;
}

// 正则表达式替换
std::string FileRenamer::regex_replace(const std::string& str, const std::regex& pattern, const std::string& replacement) {
    return std::regex_replace(str, pattern, replacement);
}

// 生成序列化编号
std::string FileRenamer::generate_serial_number(int index) {
    std::stringstream ss;
    if (serialization_config_.padding > 0) {
        ss << std::setw(serialization_config_.padding) << std::setfill('0') << index;
    } else {
        ss << index;
    }
    return ss.str();
}

// 生成随机字符串
std::string FileRenamer::generate_random_string(int length) {
    const std::string chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    std::string result;
    result.reserve(length);

    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<> distribution(0, chars.size() - 1);

    for (int i = 0; i < length; ++i) {
        result += chars[distribution(generator)];
    }

    return result;
}

// 生成时间戳
std::string FileRenamer::generate_timestamp(const fs::path& file_path) {
    std::string result;

    try {
        std::filesystem::file_time_type file_time;

        switch (timestamp_config_.time_type) {
            case TimestampConfig::TimeType::Created:
                file_time = std::filesystem::last_write_time(file_path);
                break;
            case TimestampConfig::TimeType::Modified:
                file_time = std::filesystem::last_write_time(file_path);
                break;
            case TimestampConfig::TimeType::Accessed:
                file_time = std::filesystem::last_write_time(file_path);
                break;
        }

        auto sys_time = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            file_time - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());

        std::time_t tt = std::chrono::system_clock::to_time_t(sys_time);
        std::tm tm = *std::localtime(&tt);

        std::stringstream ss;
        ss << std::put_time(&tm, timestamp_config_.format.c_str());
        result = ss.str();
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "生成时间戳失败: " << e.what() << std::endl;
    }

    return result;
}

std::string FileRenamer::apply_rename_rules(const std::string& original_filename, int index) {
    std::string new_filename = original_filename;

    // 应用字符串编辑操作
    for (const auto& op : string_edit_operations_) {
        StringEditOperation operation = std::get<0>(op);
        const std::string& value = std::get<1>(op);
        int position = std::get<2>(op);

        switch (operation) {
            case StringEditOperation::Insert:
                new_filename = insert_text(new_filename, value, position);
                break;
            case StringEditOperation::Delete:
                new_filename = delete_chars(new_filename, position, value.length());
                break;
            case StringEditOperation::Replace:
                new_filename = replace_text(new_filename, value, "");
                break;
            case StringEditOperation::Trim:
                new_filename = trim_text(new_filename);
                break;
            case StringEditOperation::CaseConvert:
                // 这里需要修改，因为CaseConvert操作需要指定CaseMode
                break;
        }
    }

    // 应用大小写转换操作
    for (const auto& mode : case_convert_operations_) {
        new_filename = convert_case(new_filename, mode);
    }

    // 应用正则表达式替换操作
    for (const auto& op : regex_replace_operations_) {
        const std::regex& pattern = std::get<0>(op);
        const std::string& replacement = std::get<1>(op);
        new_filename = regex_replace(new_filename, pattern, replacement);
    }

    // 应用序列化命名
    if (serialization_config_.start != 0) {
        std::string serial_number = generate_serial_number(index);
        new_filename = serial_number + "_" + new_filename;
    }

    // 应用随机化命名
    if (randomization_config_.length > 0) {
        std::string random_string = generate_random_string(randomization_config_.length);
        new_filename = random_string + "_" + new_filename;
    }

    // 应用时间戳命名
    if (!timestamp_config_.format.empty()) {
        std::string timestamp = generate_timestamp(fs::path(new_filename));
        new_filename = timestamp + "_" + new_filename;
    }

    return new_filename;
}

std::string FileRenamer::clean_filename(const std::string& filename) {
    std::string cleaned = filename;

    // 移除或替换无效的文件名字符
    const std::string invalid_chars = "<>:\"/\\|?*";
    for (char c : invalid_chars) {
        std::replace(cleaned.begin(), cleaned.end(), c, '_');
    }

    // 移除前导和尾随空格
    cleaned = trim_text(cleaned);

    // 确保文件名不会太长
    const int max_length = 255;
    if (cleaned.length() > max_length) {
        cleaned = cleaned.substr(0, max_length);
    }

    return cleaned;
}

fs::path FileRenamer::resolve_conflict(const fs::path& target_path) {
    fs::path resolved_path = target_path;

    if (fs::exists(resolved_path)) {
        // 冲突解决策略
        switch (conflict_strategy_) {
            case ConflictResolutionStrategy::AutoRename:
                {
                    std::string filename = resolved_path.stem().string();
                    std::string extension = resolved_path.extension().string();
                    int counter = 1;

                    do {
                        resolved_path = resolved_path.parent_path() / (filename + "_" + std::to_string(counter) + extension);
                        counter++;
                    } while (fs::exists(resolved_path));
                }
                break;
            case ConflictResolutionStrategy::Skip:
                // 跳过此文件，返回空路径
                resolved_path = fs::path();
                break;
            case ConflictResolutionStrategy::Error:
                // 报错中断，这里不需要处理，因为execute_rename函数会处理
                break;
        }
    }

    return resolved_path;
}