#pragma once

#include <filesystem>
#include <vector>
#include <string>
#include <functional>

namespace fs = std::filesystem;

class FileScanner {
public:
    struct FilterOptions {
        std::vector<std::string> extensions; // 允许的文件扩展名列表
        std::uintmax_t min_size = 0;        // 最小文件大小（字节）
        std::uintmax_t max_size = UINTMAX_MAX; // 最大文件大小（字节）
        bool include_readonly = true;       // 是否包含只读文件
        bool include_hidden = false;        // 是否包含隐藏文件
    };

    FileScanner(const fs::path& root_dir, bool recursive = true);
    
    // 设置过滤选项
    void setFilterOptions(const FilterOptions& options);
    
    // 执行扫描并返回符合条件的文件列表
    std::vector<fs::path> scan();
    
private:
    fs::path root_dir_;
    bool recursive_;
    FilterOptions filter_options_;
    
    // 检查文件是否符合过滤条件
    bool isFileMatching(const fs::path& file_path) const;
    
    // 递归扫描目录
    void scanDirectory(const fs::path& dir_path, std::vector<fs::path>& result) const;
};
