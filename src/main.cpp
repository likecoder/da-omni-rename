#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <stdexcept>

#include "FileRenamer.h"

using namespace std;
namespace fs = std::filesystem;

// 显示帮助信息
void show_help() {
    cout << "批量文件重命名系统 v1.0" << endl;
    cout << "用法: omni-rename [选项] 目标目录" << endl;
    cout << endl;
    cout << "选项:" << endl;
    cout << "  -h, --help                显示此帮助信息" << endl;
    cout << "  -e, --extensions <ext>   按文件扩展名筛选（多个扩展名用逗号分隔）" << endl;
    cout << "  -s, --size <min>,<max>  按文件大小范围筛选（单位：字节）" << endl;
    cout << "  -r, --readonly            包含只读文件" << endl;
    cout << "  -H, --hidden              包含隐藏文件" << endl;
    cout << endl;
    cout << "字符串编辑选项:" << endl;
    cout << "  -i, --insert <pos>,<text>  在指定位置插入文本" << endl;
    cout << "  -d, --delete <start>,<count> 删除指定范围的字符" << endl;
    cout << "  -R, --replace <old>,<new>   替换文本（默认替换所有匹配项）" << endl;
    cout << "  -o, --replace-one <old>,<new> 替换首个匹配的文本" << endl;
    cout << "  -t, --trim                修剪文件名首尾的空格和不可见字符" << endl;
    cout << endl;
    cout << "大小写转换选项:" << endl;
    cout << "  --upper                    转换为全大写" << endl;
    cout << "  --lower                    转换为全小写" << endl;
    cout << "  --title                    转换为首字母大写" << endl;
    cout << "  --invert                   反转大小写" << endl;
    cout << endl;
    cout << "正则表达式选项:" << endl;
    cout << "  --regex <pattern>,<replacement>  正则表达式替换" << endl;
    cout << endl;
    cout << "序列化选项:" << endl;
    cout << "  --serial <start>,<increment>,<padding>  序列化配置" << endl;
    cout << endl;
    cout << "随机化选项:" << endl;
    cout << "  --random <length>         生成指定长度的随机字符串" << endl;
    cout << "  --uuid                     生成UUID作为文件名" << endl;
    cout << endl;
    cout << "时间戳选项:" << endl;
    cout << "  --timestamp <format>      生成时间戳（格式：YYYY-MM-DD HH:MM:SS）" << endl;
    cout << "  --time-type <type>        时间类型（created, modified, accessed）" << endl;
    cout << endl;
    cout << "冲突解决选项:" << endl;
    cout << "  --auto-rename              自动重命名副本（默认）" << endl;
    cout << "  --skip                     跳过冲突文件" << endl;
    cout << "  --error                    冲突时报错中断" << endl;
    cout << endl;
    cout << "操作选项:" << endl;
    cout << "  --preview                  预演重命名操作（不实际修改文件）" << endl;
    cout << "  --execute                  执行重命名操作" << endl;
    cout << "  --undo                     撤销上一次重命名操作" << endl;
    cout << "  --export-log <path>       导出操作日志" << endl;
    cout << "  --export-undo <path>      导出撤销脚本" << endl;
    cout << endl;
    cout << "示例:" << endl;
    cout << "  omni-rename --extensions txt,doc --trim --upper --execute C:\\Documents" << endl;
    cout << "  omni-rename --regex \"^(.*)\\\\.(.*)$\" \"$2_$1\" --execute C:\\Images" << endl;
    cout << "  omni-rename --serial 1,1,3 --execute C:\\Photos" << endl;
}

// 解析命令行参数
void parse_arguments(int argc, char* argv[], FileRenamer& renamer, fs::path& target_directory, bool& preview, bool& execute, bool& undo, fs::path& log_path, fs::path& undo_script_path) {
    if (argc < 2) {
        show_help();
        exit(0);
    }

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            show_help();
            exit(0);
        } else if (arg == "-e" || arg == "--extensions") {
            if (i + 1 < argc) {
                string extensions_str = argv[i + 1];
                vector<string> extensions;
                size_t pos = 0;

                while ((pos = extensions_str.find(',')) != string::npos) {
                    extensions.push_back(extensions_str.substr(0, pos));
                    extensions_str.erase(0, pos + 1);
                }

                if (!extensions_str.empty()) {
                    extensions.push_back(extensions_str);
                }

                FileFilter filter = renamer.get_file_filter(); // 注意：这里需要在FileRenamer类中添加get_file_filter()方法
                filter.extensions = extensions;
                renamer.set_file_filter(filter);

                i++;
            } else {
                throw invalid_argument("--extensions选项需要指定扩展名列表");
            }
        } else if (arg == "-s" || arg == "--size") {
            if (i + 1 < argc) {
                string size_str = argv[i + 1];
                size_t comma_pos = size_str.find(',');

                if (comma_pos != string::npos) {
                    uintmax_t min_size = stoull(size_str.substr(0, comma_pos));
                    uintmax_t max_size = stoull(size_str.substr(comma_pos + 1));

                    FileFilter filter = renamer.get_file_filter();
                    filter.min_size = min_size;
                    filter.max_size = max_size;
                    renamer.set_file_filter(filter);
                } else {
                    throw invalid_argument("--size选项需要指定最小和最大文件大小");
                }

                i++;
            } else {
                throw invalid_argument("--size选项需要指定文件大小范围");
            }
        } else if (arg == "-r" || arg == "--readonly") {
            FileFilter filter = renamer.get_file_filter();
            filter.include_readonly = true;
            renamer.set_file_filter(filter);
        } else if (arg == "-H" || arg == "--hidden") {
            FileFilter filter = renamer.get_file_filter();
            filter.include_hidden = true;
            renamer.set_file_filter(filter);
        } else if (arg == "-i" || arg == "--insert") {
            if (i + 1 < argc) {
                string insert_str = argv[i + 1];
                size_t comma_pos = insert_str.find(',');

                if (comma_pos != string::npos) {
                    int position = stoi(insert_str.substr(0, comma_pos));
                    string text = insert_str.substr(comma_pos + 1);
                    renamer.add_string_edit_operation(StringEditOperation::Insert, text, position);
                } else {
                    throw invalid_argument("--insert选项需要指定位置和文本");
                }

                i++;
            } else {
                throw invalid_argument("--insert选项需要指定插入的位置和文本");
            }
        } else if (arg == "-d" || arg == "--delete") {
            if (i + 1 < argc) {
                string delete_str = argv[i + 1];
                size_t comma_pos = delete_str.find(',');

                if (comma_pos != string::npos) {
                    int start = stoi(delete_str.substr(0, comma_pos));
                    int count = stoi(delete_str.substr(comma_pos + 1));
                    renamer.add_string_edit_operation(StringEditOperation::Delete, to_string(start) + "," + to_string(count));
                } else {
                    throw invalid_argument("--delete选项需要指定起始位置和删除字符数");
                }

                i++;
            } else {
                throw invalid_argument("--delete选项需要指定删除的起始位置和字符数");
            }
        } else if (arg == "-R" || arg == "--replace") {
            if (i + 1 < argc) {
                string replace_str = argv[i + 1];
                size_t comma_pos = replace_str.find(',');

                if (comma_pos != string::npos) {
                    string old_text = replace_str.substr(0, comma_pos);
                    string new_text = replace_str.substr(comma_pos + 1);
                    renamer.add_string_edit_operation(StringEditOperation::Replace, old_text + "," + new_text + ",true");
                } else {
                    throw invalid_argument("--replace选项需要指定旧文本和新文本");
                }

                i++;
            } else {
                throw invalid_argument("--replace选项需要指定替换的旧文本和新文本");
            }
        } else if (arg == "-o" || arg == "--replace-one") {
            if (i + 1 < argc) {
                string replace_str = argv[i + 1];
                size_t comma_pos = replace_str.find(',');

                if (comma_pos != string::npos) {
                    string old_text = replace_str.substr(0, comma_pos);
                    string new_text = replace_str.substr(comma_pos + 1);
                    renamer.add_string_edit_operation(StringEditOperation::Replace, old_text + "," + new_text + ",false");
                } else {
                    throw invalid_argument("--replace-one选项需要指定旧文本和新文本");
                }

                i++;
            } else {
                throw invalid_argument("--replace-one选项需要指定替换的旧文本和新文本");
            }
        } else if (arg == "-t" || arg == "--trim") {
            renamer.add_string_edit_operation(StringEditOperation::Trim, "");
        } else if (arg == "--upper") {
            renamer.add_case_convert_operation(CaseMode::Upper);
        } else if (arg == "--lower") {
            renamer.add_case_convert_operation(CaseMode::Lower);
        } else if (arg == "--title") {
            renamer.add_case_convert_operation(CaseMode::Title);
        } else if (arg == "--invert") {
            renamer.add_case_convert_operation(CaseMode::Invert);
        } else if (arg == "--regex") {
            if (i + 1 < argc) {
                string regex_str = argv[i + 1];
                size_t comma_pos = regex_str.find(',');

                if (comma_pos != string::npos) {
                    string pattern = regex_str.substr(0, comma_pos);
                    string replacement = regex_str.substr(comma_pos + 1);
                    renamer.add_regex_replace_operation(pattern, replacement);
                } else {
                    throw invalid_argument("--regex选项需要指定正则表达式模式和替换字符串");
                }

                i++;
            } else {
                throw invalid_argument("--regex选项需要指定正则表达式模式和替换字符串");
            }
        } else if (arg == "--serial") {
            if (i + 1 < argc) {
                string serial_str = argv[i + 1];
                vector<string> parts;
                size_t pos = 0;

                while ((pos = serial_str.find(',')) != string::npos) {
                    parts.push_back(serial_str.substr(0, pos));
                    serial_str.erase(0, pos + 1);
                }

                if (!serial_str.empty()) {
                    parts.push_back(serial_str);
                }

                if (parts.size() != 3) {
                    throw invalid_argument("--serial选项需要指定起始值、增量步长和填充位宽");
                }

                SerializationConfig config;
                config.start = stoi(parts[0]);
                config.increment = stoi(parts[1]);
                config.padding = stoi(parts[2]);
                renamer.set_serialization_config(config);

                i++;
            } else {
                throw invalid_argument("--serial选项需要指定序列化配置");
            }
        } else if (arg == "--random") {
            if (i + 1 < argc) {
                int length = stoi(argv[i + 1]);
                RandomizationConfig config;
                config.length = length;
                config.use_uuid = false;
                renamer.set_randomization_config(config);
                i++;
            } else {
                throw invalid_argument("--random选项需要指定随机字符串的长度");
            }
        } else if (arg == "--uuid") {
            RandomizationConfig config;
            config.length = 0;
            config.use_uuid = true;
            renamer.set_randomization_config(config);
        } else if (arg == "--timestamp") {
            if (i + 1 < argc) {
                string format = argv[i + 1];
                TimestampConfig config;
                config.format = format;
                renamer.set_timestamp_config(config);
                i++;
            } else {
                throw invalid_argument("--timestamp选项需要指定时间戳格式");
            }
        } else if (arg == "--time-type") {
            if (i + 1 < argc) {
                string type_str = argv[i + 1];
                TimestampConfig::TimeType time_type;

                if (type_str == "created") {
                    time_type = TimestampConfig::TimeType::Created;
                } else if (type_str == "modified") {
                    time_type = TimestampConfig::TimeType::Modified;
                } else if (type_str == "accessed") {
                    time_type = TimestampConfig::TimeType::Accessed;
                } else {
                    throw invalid_argument("无效的时间类型: " + type_str);
                }

                TimestampConfig config = renamer.get_timestamp_config(); // 注意：这里需要在FileRenamer类中添加get_timestamp_config()方法
                config.time_type = time_type;
                renamer.set_timestamp_config(config);

                i++;
            } else {
                throw invalid_argument("--time-type选项需要指定时间类型");
            }
        } else if (arg == "--auto-rename") {
            renamer.set_conflict_resolution_strategy(ConflictResolutionStrategy::AutoRename);
        } else if (arg == "--skip") {
            renamer.set_conflict_resolution_strategy(ConflictResolutionStrategy::Skip);
        } else if (arg == "--error") {
            renamer.set_conflict_resolution_strategy(ConflictResolutionStrategy::Error);
        } else if (arg == "--preview") {
            preview = true;
        } else if (arg == "--execute") {
            execute = true;
        } else if (arg == "--undo") {
            undo = true;
        } else if (arg == "--export-log") {
            if (i + 1 < argc) {
                log_path = argv[i + 1];
                i++;
            } else {
                throw invalid_argument("--export-log选项需要指定日志文件路径");
            }
        } else if (arg == "--export-undo") {
            if (i + 1 < argc) {
                undo_script_path = argv[i + 1];
                i++;
            } else {
                throw invalid_argument("--export-undo选项需要指定撤销脚本文件路径");
            }
        } else {
            // 最后一个参数应该是目标目录
            if (i == argc - 1) {
                target_directory = arg;
            } else {
                throw invalid_argument("无效的选项: " + arg);
            }
        }
    }

    // 检查是否指定了目标目录
    if (target_directory.empty()) {
        throw invalid_argument("必须指定目标目录");
    }

    // 检查目标目录是否存在
    if (!fs::exists(target_directory) || !fs::is_directory(target_directory)) {
        throw invalid_argument("目标目录不存在或不是一个目录: " + target_directory.string());
    }
}

int main(int argc, char* argv[]) {
    try {
        FileRenamer renamer;
        fs::path target_directory;
        bool preview = false;
        bool execute = false;
        bool undo = false;
        fs::path log_path;
        fs::path undo_script_path;

        // 解析命令行参数
        parse_arguments(argc, argv, renamer, target_directory, preview, execute, undo, log_path, undo_script_path);

        // 设置目标目录
        renamer.set_target_directory(target_directory);

        // 执行预演操作
        if (preview) {
            cout << "预演重命名操作..." << endl;
            vector<pair<fs::path, fs::path>> preview_list = renamer.preview_rename();

            if (preview_list.empty()) {
                cout << "没有找到符合条件的文件" << endl;
            } else {
                cout << "\n重命名预览:" << endl;
                cout << "序号\t原始文件名\t\t\t新文件名" << endl;
                cout << "----------------------------------------------------------------------" << endl;

                for (int i = 0; i < preview_list.size(); ++i) {
                    const fs::path& original_path = preview_list[i].first;
                    const fs::path& new_path = preview_list[i].second;
                    cout << i + 1 << "\t" << original_path.filename() << "\t\t" << new_path.filename() << endl;
                }

                cout << "\n共找到 " << preview_list.size() << " 个文件" << endl;
            }
        }

        // 执行重命名操作
        if (execute) {
            cout << "执行重命名操作..." << endl;
            bool success = renamer.execute_rename();

            if (success) {
                cout << "重命名操作完成！" << endl;

                // 导出操作日志
                if (!log_path.empty()) {
                    if (renamer.export_log(log_path)) {
                        cout << "操作日志已导出到: " << log_path << endl;
                    } else {
                        cout << "导出操作日志失败" << endl;
                    }
                }

                // 导出撤销脚本
                if (!undo_script_path.empty()) {
                    if (renamer.export_undo_script(undo_script_path)) {
                        cout << "撤销脚本已导出到: " << undo_script_path << endl;
                    } else {
                        cout << "导出撤销脚本失败" << endl;
                    }
                }
            } else {
                cout << "重命名操作失败！" << endl;
            }
        }

        // 执行撤销操作
        if (undo) {
            cout << "执行撤销操作..." << endl;
            bool success = renamer.undo_rename();

            if (success) {
                cout << "撤销操作完成！" << endl;
            } else {
                cout << "撤销操作失败！" << endl;
            }
        }

        // 如果没有指定任何操作，显示帮助信息
        if (!preview && !execute && !undo) {
            show_help();
        }

    } catch (const exception& e) {
        cerr << "错误: " << e.what() << endl;
        cerr << "使用 --help 选项查看用法" << endl;
        return 1;
    }

    return 0;
}
