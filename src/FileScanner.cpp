#include "FileScanner.h"
#include "StringEditor.h"
#include <iostream>

namespace fs = std::filesystem;

FileScanner::FileScanner(const fs::path& root_dir, bool recursive)
    : root_dir_(root_dir), recursive_(recursive) {
}

void FileScanner::setFilterOptions(const FilterOptions& options) {
    filter_options_ = options;
}

std::vector<fs::path> FileScanner::scan() {
    std::vector<fs::path> result;
    
    if (fs::exists(root_dir_) && fs::is_directory(root_dir_)) {
        scanDirectory(root_dir_, result);
    } else {
        std::cerr << "Error: Root directory does not exist or is not a directory: " << root_dir_ << std::endl;
    }
    
    return result;
}

bool FileScanner::isFileMatching(const fs::path& file_path) const {
    try {
        // 检查文件属性
        const fs::file_status status = fs::status(file_path);
        
        // 检查是否为文件
        if (!fs::is_regular_file(status)) {
            return false;
        }
        
        // 检查隐藏文件
        if (file_path.filename().string().front() == '.' && !filter_options_.include_hidden) {
            return false;
        }
        
        // 检查只读属性
        #ifdef _WIN32
        bool has_read_perm = (status.permissions() & fs::perms::owner_read) != fs::perms::none;
        bool has_write_perm = (status.permissions() & fs::perms::owner_write) != fs::perms::none;
        bool is_readonly = has_read_perm && !has_write_perm;
        if (is_readonly && !filter_options_.include_readonly) {
            return false;
        }
        #endif
        
        // 检查文件大小
        const std::uintmax_t file_size = fs::file_size(file_path);
        if (file_size < filter_options_.min_size || file_size > filter_options_.max_size) {
            return false;
        }
        
        // 检查文件扩展名
        if (!filter_options_.extensions.empty()) {
            const std::string extension = file_path.extension().string();
            const std::string lower_ext = StringEditor::toLowerCase(extension);
            
            bool found = false;
            for (const std::string& ext : filter_options_.extensions) {
                const std::string lower_filter_ext = StringEditor::toLowerCase(ext);
                if (lower_ext == lower_filter_ext) {
                    found = true;
                    break;
                }
            }
            
            if (!found) {
                return false;
            }
        }
        
        return true;
    } catch (const fs::filesystem_error& e) {
        std::cerr << "Error checking file: " << file_path << ": " << e.what() << std::endl;
        return false;
    }
}

void FileScanner::scanDirectory(const fs::path& dir_path, std::vector<fs::path>& result) const {
    try {
        for (const auto& entry : fs::directory_iterator(dir_path)) {
            const fs::path entry_path = entry.path();
            
            if (fs::is_directory(entry_path)) {
                if (recursive_) {
                    scanDirectory(entry_path, result);
                }
            } else if (fs::is_regular_file(entry_path)) {
                if (isFileMatching(entry_path)) {
                    result.push_back(entry_path);
                }
            }
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "Error scanning directory: " << dir_path << ": " << e.what() << std::endl;
    }
}
