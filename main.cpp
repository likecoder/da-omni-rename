#include "include/OmniRename.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>
#include <sstream>

using namespace OmniRename;

// 函数声明
void print_help();
void print_results(const std::vector<RenameResult>& results);
std::vector<std::string> split_string(const std::string& str, char delimiter);

int main(int argc, char* argv[]) {
    OmniRenameEngine engine;
    FileFilter filter;
    OperationOptions options;
    std::vector<StringEditOperation> string_operations;
    std::optional<RegexReplaceOperation> regex_operation;
    std::optional<SerializeParams> serialize_params;
    std::optional<RandomizeParams> randomize_params;
    std::optional<TimestampParams> timestamp_params;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "--help" || arg == "-h") {
            print_help();
            return 0;
        } else if (arg == "--dir" || arg == "-d") {
            if (i + 1 < argc) {
                engine.set_target_directory(argv[++i]);
            } else {
                std::cerr << "错误：--dir 参数需要指定目录路径" << std::endl;
                return 1;
            }
        } else if (arg == "--ext" || arg == "-e") {
            if (i + 1 < argc) {
                std::string exts = argv[++i];
                filter.extensions = split_string(exts, ',');
            } else {
                std::cerr << "错误：--ext 参数需要指定扩展名列表" << std::endl;
                return 1;
            }
        } else if (arg == "--min-size") {
            if (i + 1 < argc) {
                filter.min_size = std::stoull(argv[++i]);
            } else {
                std::cerr << "错误：--min-size 参数需要指定最小文件大小" << std::endl;
                return 1;
            }
        } else if (arg == "--max-size") {
            if (i + 1 < argc) {
                filter.max_size = std::stoull(argv[++i]);
            } else {
                std::cerr << "错误：--max-size 参数需要指定最大文件大小" << std::endl;
                return 1;
            }
        } else if (arg == "--include-hidden") {
            filter.include_hidden = true;
        } else if (arg == "--exclude-readonly") {
            filter.include_readonly = false;
        } else if (arg == "--prefix") {
            if (i + 1 < argc) {
                StringEditOperation op;
                op.type = StringEditType::INSERT;
                op.insert_text = argv[++i];
                op.insert_position = 0;
                string_operations.push_back(op);
            } else {
                std::cerr << "错误：--prefix 参数需要指定前缀文本" << std::endl;
                return 1;
            }
        } else if (arg == "--suffix") {
            if (i + 1 < argc) {
                StringEditOperation op;
                op.type = StringEditType::INSERT;
                op.insert_text = argv[++i];
                string_operations.push_back(op);
            } else {
                std::cerr << "错误：--suffix 参数需要指定后缀文本" << std::endl;
                return 1;
            }
        } else if (arg == "--replace") {
            if (i + 2 < argc) {
                StringEditOperation op;
                op.type = StringEditType::REPLACE;
                op.replace_old = argv[++i];
                op.replace_new = argv[++i];
                string_operations.push_back(op);
            } else {
                std::cerr << "错误：--replace 参数需要指定旧文本和新文本" << std::endl;
                return 1;
            }
        } else if (arg == "--regex") {
            if (i + 2 < argc) {
                RegexReplaceOperation op;
                op.pattern = std::regex(argv[++i]);
                op.replacement = argv[++i];
                regex_operation = op;
            } else {
                std::cerr << "错误：--regex 参数需要指定正则表达式模式和替换字符串" << std::endl;
                return 1;
            }
        } else if (arg == "--upper") {
            StringEditOperation op;
            op.type = StringEditType::CASE_CONVERT;
            op.case_type = CaseConvertType::UPPER;
            string_operations.push_back(op);
        } else if (arg == "--lower") {
            StringEditOperation op;
            op.type = StringEditType::CASE_CONVERT;
            op.case_type = CaseConvertType::LOWER;
            string_operations.push_back(op);
        } else if (arg == "--title") {
            StringEditOperation op;
            op.type = StringEditType::CASE_CONVERT;
            op.case_type = CaseConvertType::TITLE;
            string_operations.push_back(op);
        } else if (arg == "--invert-case") {
            StringEditOperation op;
            op.type = StringEditType::CASE_CONVERT;
            op.case_type = CaseConvertType::INVERT;
            string_operations.push_back(op);
        } else if (arg == "--trim") {
            StringEditOperation op;
            op.type = StringEditType::TRIM;
            string_operations.push_back(op);
        } else if (arg == "--sequence") {
            SerializeParams params;
            
            // 解析序列参数
            while (i + 1 < argc) {
                std::string next_arg = argv[i + 1];
                
                if (next_arg == "--start") {
                    if (i + 2 < argc) {
                        params.start = std::stoi(argv[i + 2]);
                        i += 2;
                    } else {
                        std::cerr << "错误：--start 参数需要指定起始编号" << std::endl;
                        return 1;
                    }
                } else if (next_arg == "--step") {
                    if (i + 2 < argc) {
                        params.step = std::stoi(argv[i + 2]);
                        i += 2;
                    } else {
                        std::cerr << "错误：--step 参数需要指定增量步长" << std::endl;
                        return 1;
                    }
                } else if (next_arg == "--pad") {
                    if (i + 2 < argc) {
                        params.pad_width = std::stoi(argv[i + 2]);
                        i += 2;
                    } else {
                        std::cerr << "错误：--pad 参数需要指定填充宽度" << std::endl;
                        return 1;
                    }
                } else if (next_arg == "--prefix") {
                    if (i + 2 < argc) {
                        params.prefix = argv[i + 2];
                        i += 2;
                    } else {
                        std::cerr << "错误：--prefix 参数需要指定前缀文本" << std::endl;
                        return 1;
                    }
                } else if (next_arg == "--suffix") {
                    if (i + 2 < argc) {
                        params.suffix = argv[i + 2];
                        i += 2;
                    } else {
                        std::cerr << "错误：--suffix 参数需要指定后缀文本" << std::endl;
                        return 1;
                    }
                } else {
                    break;
                }
            }
            
            serialize_params = params;
        } else if (arg == "--random") {
            RandomizeParams params;
            
            // 解析随机参数
            while (i + 1 < argc) {
                std::string next_arg = argv[i + 1];
                
                if (next_arg == "--length") {
                    if (i + 2 < argc) {
                        params.length = std::stoi(argv[i + 2]);
                        i += 2;
                    } else {
                        std::cerr << "错误：--length 参数需要指定随机字符串长度" << std::endl;
                        return 1;
                    }
                } else if (next_arg == "--no-uppercase") {
                    params.include_uppercase = false;
                    i += 1;
                } else if (next_arg == "--no-lowercase") {
                    params.include_lowercase = false;
                    i += 1;
                } else if (next_arg == "--no-numbers") {
                    params.include_numbers = false;
                    i += 1;
                } else if (next_arg == "--symbols") {
                    params.include_symbols = true;
                    i += 1;
                } else if (next_arg == "--uuid") {
                    params.type = RandomizeParams::Type::UUID;
                    i += 1;
                } else {
                    break;
                }
            }
            
            randomize_params = params;
        } else if (arg == "--timestamp") {
            if (i + 1 < argc) {
                TimestampParams params;
                params.format = argv[++i];
                
                // 解析时间戳参数
                while (i + 1 < argc) {
                    std::string next_arg = argv[i + 1];
                    
                    if (next_arg == "--creation") {
                        params.source = TimestampParams::Source::CREATION;
                        i += 1;
                    } else if (next_arg == "--modification") {
                        params.source = TimestampParams::Source::MODIFICATION;
                        i += 1;
                    } else if (next_arg == "--access") {
                        params.source = TimestampParams::Source::ACCESS;
                        i += 1;
                    } else {
                        break;
                    }
                }
                
                timestamp_params = params;
            } else {
                std::cerr << "错误：--timestamp 参数需要指定时间戳格式" << std::endl;
                return 1;
            }
        } else if (arg == "--preview") {
            options.preview_only = true;
        } else if (arg == "--no-backup") {
            options.create_backup = false;
        } else if (arg == "--backup-file") {
            if (i + 1 < argc) {
                options.backup_file = argv[++i];
            } else {
                std::cerr << "错误：--backup-file 参数需要指定备份文件名" << std::endl;
                return 1;
            }
        } else if (arg == "--conflict") {
            if (i + 1 < argc) {
                std::string conflict_str = argv[++i];
                
                if (conflict_str == "auto-rename") {
                    options.conflict_resolution = ConflictResolution::AUTO_RENAME;
                } else if (conflict_str == "skip") {
                    options.conflict_resolution = ConflictResolution::SKIP;
                } else if (conflict_str == "abort") {
                    options.conflict_resolution = ConflictResolution::ABORT;
                } else if (conflict_str == "overwrite") {
                    options.conflict_resolution = ConflictResolution::OVERWRITE;
                } else {
                    std::cerr << "错误：无效的冲突解决策略：" << conflict_str << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "错误：--conflict 参数需要指定冲突解决策略" << std::endl;
                return 1;
            }
        } else if (arg == "--undo") {
            std::string backup_file;
            
            if (i + 1 < argc) {
                backup_file = argv[++i];
            }
            
            if (engine.undo(backup_file)) {
                std::cout << "撤销操作成功" << std::endl;
            } else {
                std::cerr << "撤销操作失败" << std::endl;
                return 1;
            }
            
            return 0;
        } else {
            std::cerr << "错误：无效的参数：" << arg << std::endl;
            print_help();
            return 1;
        }
    }
    
    // 设置引擎参数
    engine.set_file_filter(filter);
    
    for (const auto& op : string_operations) {
        engine.add_string_edit_operation(op);
    }
    
    if (regex_operation) {
        engine.set_regex_replace_operation(*regex_operation);
    }
    
    if (serialize_params) {
        engine.set_serialize_params(*serialize_params);
    }
    
    if (randomize_params) {
        engine.set_randomize_params(*randomize_params);
    }
    
    if (timestamp_params) {
        engine.set_timestamp_params(*timestamp_params);
    }
    
    engine.set_operation_options(options);
    
    // 执行重命名操作
    try {
        std::vector<RenameResult> results = engine.execute();
        print_results(results);
        
        // 检查是否有失败的操作
        bool has_failures = std::any_of(results.begin(), results.end(), 
            [](const RenameResult& result) { return !result.success; });
        
        return has_failures ? 1 : 0;
    } catch (const std::exception& e) {
        std::cerr << "错误：" << e.what() << std::endl;
        return 1;
    }
}

void print_help() {
    std::cout << "Omni-Rename - 全能批量文件重命名系统" << std::endl;
    std::cout << std::endl;
    std::cout << "用法：omni-rename [选项]" << std::endl;
    std::cout << std::endl;
    std::cout << "主要选项：" << std::endl;
    std::cout << "  --help, -h              显示此帮助信息" << std::endl;
    std::cout << "  --dir, -d <目录>        指定目标目录" << std::endl;
    std::cout << "  --preview                预览操作，不实际修改文件" << std::endl;
    std::cout << "  --undo [备份文件]        撤销最后一次操作" << std::endl;
    std::cout << std::endl;
    std::cout << "文件过滤选项：" << std::endl;
    std::cout << "  --ext, -e <扩展名列表>  按扩展名筛选（如：.txt,.jpg）" << std::endl;
    std::cout << "  --min-size <大小>        最小文件大小（字节）" << std::endl;
    std::cout << "  --max-size <大小>        最大文件大小（字节）" << std::endl;
    std::cout << "  --include-hidden         包含隐藏文件" << std::endl;
    std::cout << "  --exclude-readonly       排除只读文件" << std::endl;
    std::cout << std::endl;
    std::cout << "字符串编辑选项：" << std::endl;
    std::cout << "  --prefix <文本>          在文件名开头添加前缀" << std::endl;
    std::cout << "  --suffix <文本>          在文件名结尾添加后缀" << std::endl;
    std::cout << "  --replace <旧文本> <新文本> 替换文件名中的文本" << std::endl;
    std::cout << "  --upper                   将文件名转换为全大写" << std::endl;
    std::cout << "  --lower                   将文件名转换为全小写" << std::endl;
    std::cout << "  --title                   将文件名转换为首字母大写" << std::endl;
    std::cout << "  --invert-case            反转文件名的大小写" << std::endl;
    std::cout << "  --trim                    去除文件名首尾的空格和不可见字符" << std::endl;
    std::cout << std::endl;
    std::cout << "正则表达式选项：" << std::endl;
    std::cout << "  --regex <模式> <替换字符串> 使用正则表达式替换文件名中的文本" << std::endl;
    std::cout << std::endl;
    std::cout << "序列编号选项：" << std::endl;
    std::cout << "  --sequence                启用序列编号" << std::endl;
    std::cout << "    --start <编号>          起始编号（默认：1）" << std::endl;
    std::cout << "    --step <增量>           增量步长（默认：1）" << std::endl;
    std::cout << "    --pad <宽度>            数字填充宽度（默认：0，不填充）" << std::endl;
    std::cout << "    --prefix <文本>         序列号前缀" << std::endl;
    std::cout << "    --suffix <文本>         序列号后缀" << std::endl;
    std::cout << std::endl;
    std::cout << "随机命名选项：" << std::endl;
    std::cout << "  --random                  启用随机命名" << std::endl;
    std::cout << "    --length <长度>         随机字符串长度（默认：8）" << std::endl;
    std::cout << "    --no-uppercase          不包含大写字母" << std::endl;
    std::cout << "    --no-lowercase          不包含小写字母" << std::endl;
    std::cout << "    --no-numbers            不包含数字" << std::endl;
    std::cout << "    --symbols               包含特殊字符" << std::endl;
    std::cout << "    --uuid                   使用UUID作为随机名称" << std::endl;
    std::cout << std::endl;
    std::cout << "时间戳选项：" << std::endl;
    std::cout << "  --timestamp <格式>        启用时间戳命名" << std::endl;
    std::cout << "    --creation               使用文件创建时间" << std::endl;
    std::cout << "    --modification           使用文件修改时间（默认）" << std::endl;
    std::cout << "    --access                 使用文件访问时间" << std::endl;
    std::cout << std::endl;
    std::cout << "时间戳格式说明符：" << std::endl;
    std::cout << "  %Y - 4位年份" << std::endl;
    std::cout << "  %m - 2位月份（01-12）" << std::endl;
    std::cout << "  %d - 2位日期（01-31）" << std::endl;
    std::cout << "  %H - 24小时制小时（00-23）" << std::endl;
    std::cout << "  %M - 分钟（00-59）" << std::endl;
    std::cout << "  %S - 秒（00-59）" << std::endl;
    std::cout << "  %a - 缩写星期几（Sun-Sat）" << std::endl;
    std::cout << "  %A - 完整星期几（Sunday-Saturday）" << std::endl;
    std::cout << "  %b - 缩写月份（Jan-Dec）" << std::endl;
    std::cout << "  %B - 完整月份（January-December）" << std::endl;
    std::cout << std::endl;
    std::cout << "安全选项：" << std::endl;
    std::cout << "  --no-backup              不创建备份文件（不推荐）" << std::endl;
    std::cout << "  --backup-file <文件名>   指定备份文件名" << std::endl;
    std::cout << "  --conflict <策略>         冲突解决策略（默认：auto-rename）" << std::endl;
    std::cout << "    auto-rename             自动重命名副本（如：file (1).txt）" << std::endl;
    std::cout << "    skip                    跳过冲突文件" << std::endl;
    std::cout << "    abort                   报错并中断操作" << std::endl;
    std::cout << "    overwrite               覆盖现有文件（不推荐）" << std::endl;
    std::cout << std::endl;
    std::cout << "示例：" << std::endl;
    std::cout << "  1. 为所有.txt文件添加前缀" << std::endl;
    std::cout << "     omni-rename --dir /path/to/files --ext .txt --prefix backup_" << std::endl;
    std::cout << std::endl;
    std::cout << "  2. 使用正则表达式替换文件名" << std::endl;
    std::cout << "     omni-rename --dir /path/to/files --regex \"(\\d{4})-(\\d{2})-(\\d{2})\" --replace \"$2/$3/$1\"" << std::endl;
    std::cout << std::endl;
    std::cout << "  3. 使用时间戳重命名文件" << std::endl;
    std::cout << "     omni-rename --dir /path/to/files --timestamp "%Y%m%d_%H%M%S"" << std::endl;
    std::cout << std::endl;
    std::cout << "  4. 使用序列编号重命名文件" << std::endl;
    std::cout << "     omni-rename --dir /path/to/files --sequence --start 1 --step 2 --pad 4" << std::endl;
    std::cout << std::endl;
    std::cout << "  5. 使用随机字符串重命名文件" << std::endl;
    std::cout << "     omni-rename --dir /path/to/files --random --length 8" << std::endl;
    std::cout << std::endl;
    std::cout << "  6. 撤销最后一次操作" << std::endl;
    std::cout << "     omni-rename --undo" << std::endl;
    std::cout << std::endl;
}

void print_results(const std::vector<RenameResult>& results) {
    std::cout << "操作结果：" << std::endl;
    std::cout << std::endl;
    
    int success_count = 0;
    int failure_count = 0;
    
    for (const auto& result : results) {
        if (result.success) {
            success_count++;
            std::cout << "✓ 成功：" << result.original_path.string() << std::endl;
            std::cout << "  → 新路径：" << result.new_path.string() << std::endl;
        } else {
            failure_count++;
            std::cout << "✗ 失败：" << result.original_path.string() << std::endl;
            std::cout << "  错误信息：" << result.error_message << std::endl;
        }
        std::cout << std::endl;
    }
    
    std::cout << "总结：" << std::endl;
    std::cout << "  成功：" << success_count << " 个文件" << std::endl;
    std::cout << "  失败：" << failure_count << " 个文件" << std::endl;
    std::cout << std::endl;
}

std::vector<std::string> split_string(const std::string& str, char delimiter) {
    std::vector<std::string> parts;
    std::stringstream ss(str);
    std::string part;
    
    while (std::getline(ss, part, delimiter)) {
        if (!part.empty()) {
            parts.push_back(part);
        }
    }
    
    return parts;
}
