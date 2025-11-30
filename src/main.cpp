#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <regex>

#include "OmniRename.h"
#include "StringEditor.h"
#include "NamingRule.h"

namespace fs = std::filesystem;

void printHelp() {
    std::cout << "OmniRename - Advanced Batch File Renaming Tool" << std::endl;
    std::cout << "Usage: omnirename [options] <directory>" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -h, --help              Show this help message" << std::endl;
    std::cout << "  -r, --recursive         Recursively scan subdirectories" << std::endl;
    std::cout << "  -e, --extension <ext>   Filter files by extension (can be used multiple times)" << std::endl;
    std::cout << "  -m, --min-size <bytes>  Minimum file size (in bytes)" << std::endl;
    std::cout << "  -M, --max-size <bytes>  Maximum file size (in bytes)" << std::endl;
    std::cout << "  -H, --include-hidden    Include hidden files" << std::endl;
    std::cout << "  -R, --include-readonly  Include read-only files" << std::endl;
    std::cout << "  -p, --prefix <text>     Add prefix to filenames" << std::endl;
    std::cout << "  -s, --suffix <text>     Add suffix to filenames" << std::endl;
    std::cout << "  -t, --timestamp <fmt>   Add timestamp to filenames (format: %Y%m%d_%H%M%S)" << std::endl;
    std::cout << "  -c, --counter <start>   Add counter starting from <start>" << std::endl;
    std::cout << "  -u, --uuid              Add UUID to filenames" << std::endl;
    std::cout << "  -l, --lowercase         Convert filenames to lowercase" << std::endl;
    std::cout << "  -U, --uppercase         Convert filenames to uppercase" << std::endl;
    std::cout << "  -T, --titlecase         Convert filenames to title case" << std::endl;
    std::cout << "  -w, --trim              Trim whitespace from filenames" << std::endl;
    std::cout << "  -P, --preview           Preview changes without modifying files" << std::endl;
    std::cout << "  -U, --undo              Undo last rename operation" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  omnirename -r -p \"IMG_\" -c 1 ./photos" << std::endl;
    std::cout << "  omnirename -e .jpg -e .png -t \"%Y%m%d_%H%M%S\" ./images" << std::endl;
    std::cout << "  omnirename -l -w ./documents" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printHelp();
        return 0;
    }
    
    OmniRename renamer;
    bool recursive = false;
    bool preview = false;
    bool undo = false;
    fs::path root_dir;
    FileScanner::FilterOptions filter_options;
    int counter_start = 1;
    bool use_counter = false;
    
    // 解析命令行参数
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printHelp();
            return 0;
        } else if (arg == "-r" || arg == "--recursive") {
            recursive = true;
        } else if (arg == "-e" || arg == "--extension") {
            if (i + 1 < argc) {
                filter_options.extensions.push_back(argv[++i]);
            }
        } else if (arg == "-m" || arg == "--min-size") {
            if (i + 1 < argc) {
                filter_options.min_size = std::stoull(argv[++i]);
            }
        } else if (arg == "-M" || arg == "--max-size") {
            if (i + 1 < argc) {
                filter_options.max_size = std::stoull(argv[++i]);
            }
        } else if (arg == "-H" || arg == "--include-hidden") {
            filter_options.include_hidden = true;
        } else if (arg == "-R" || arg == "--include-readonly") {
            filter_options.include_readonly = true;
        } else if (arg == "-p" || arg == "--prefix") {
            if (i + 1 < argc) {
                renamer.addEditOperation([prefix = std::string(argv[++i])](const std::string& str) {
                    return StringEditor::insertPrefix(str, prefix);
                });
            }
        } else if (arg == "-s" || arg == "--suffix") {
            if (i + 1 < argc) {
                renamer.addEditOperation([suffix = std::string(argv[++i])](const std::string& str) {
                    return StringEditor::insertSuffix(str, suffix);
                });
            }
        } else if (arg == "-t" || arg == "--timestamp") {
            if (i + 1 < argc) {
                std::string format = argv[++i];
                renamer.addEditOperation([format](const std::string& str) {
                    // 这里需要文件路径来获取时间戳，所以暂时不实现
                    // 实际使用中需要在构建重命名对时处理
                    return str;
                });
            }
        } else if (arg == "-c" || arg == "--counter") {
            if (i + 1 < argc) {
                counter_start = std::stoi(argv[++i]);
                use_counter = true;
            }
        } else if (arg == "-u" || arg == "--uuid") {
            renamer.addEditOperation([](const std::string& str) {
                std::string uuid = NamingRule::generateUUID();
                size_t dot_pos = str.find_last_of('.');
                if (dot_pos != std::string::npos) {
                    return str.substr(0, dot_pos) + "_" + uuid + str.substr(dot_pos);
                } else {
                    return str + "_" + uuid;
                }
            });
        } else if (arg == "-l" || arg == "--lowercase") {
            renamer.addEditOperation([](const std::string& str) {
                return StringEditor::toLowerCase(str);
            });
        } else if (arg == "-U" || arg == "--uppercase") {
            renamer.addEditOperation([](const std::string& str) {
                return StringEditor::toUpperCase(str);
            });
        } else if (arg == "-T" || arg == "--titlecase") {
            renamer.addEditOperation([](const std::string& str) {
                return StringEditor::toTitleCase(str);
            });
        } else if (arg == "-w" || arg == "--trim") {
            renamer.addEditOperation([](const std::string& str) {
                return StringEditor::trim(str);
            });
        } else if (arg == "-P" || arg == "--preview") {
            preview = true;
        } else if (arg == "--undo") {
            undo = true;
        } else {
            if (!root_dir.empty()) {
                std::cerr << "Error: Multiple directory arguments specified." << std::endl;
                return 1;
            }
            root_dir = arg;
        }
    }
    
    if (undo) {
        renamer.undo();
        return 0;
    }
    
    if (root_dir.empty()) {
        std::cerr << "Error: No directory specified." << std::endl;
        printHelp();
        return 1;
    }
    
    if (!fs::exists(root_dir) || !fs::is_directory(root_dir)) {
        std::cerr << "Error: Directory does not exist or is not a directory: " << root_dir << std::endl;
        return 1;
    }
    
    // 设置扫描参数
    renamer.setScanParameters(root_dir, recursive);
    renamer.setFilterOptions(filter_options);
    
    // 处理计数器
    if (use_counter) {
        renamer.addEditOperation([counter = counter_start, counter_start](const std::string& str) mutable {
            NamingRule::CounterOptions options;
            options.start = counter_start;
            options.step = 1;
            options.padding = 4;
            std::string counter_str = NamingRule::generateCounter(counter++, options);
            size_t dot_pos = str.find_last_of('.');
            if (dot_pos != std::string::npos) {
                return str.substr(0, dot_pos) + "_" + counter_str + str.substr(dot_pos);
            } else {
                return str + "_" + counter_str;
            }
        });
    }
    
    if (preview) {
        renamer.preview();
    } else {
        renamer.execute();
    }
    
    return 0;
}
