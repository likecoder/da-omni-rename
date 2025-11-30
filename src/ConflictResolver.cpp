#include "ConflictResolver.h"
#include <iostream>
#include <regex>

namespace fs = std::filesystem;

ConflictResolver::ConflictResolver(ResolutionStrategy strategy) 
    : strategy_(strategy) {
}

void ConflictResolver::setResolutionStrategy(ResolutionStrategy strategy) {
    strategy_ = strategy;
}

std::vector<ConflictResolver::ConflictInfo> ConflictResolver::resolveConflicts(const std::vector<std::pair<fs::path, fs::path>>& rename_pairs) {
    std::vector<ConflictInfo> resolved;
    std::unordered_map<std::string, int> path_counts;
    
    for (const auto& pair : rename_pairs) {
        const fs::path& original_path = pair.first;
        fs::path target_path = pair.second;
        bool is_conflict = false;
        
        // 检查目标路径是否存在或已被使用
        if (pathExists(target_path) || path_counts.find(target_path.string()) != path_counts.end()) {
            is_conflict = true;
            
            switch (strategy_) {
                case ResolutionStrategy::RenameCopy:
                    target_path = generateUniquePath(target_path);
                    break;
                case ResolutionStrategy::Skip:
                    std::cout << "Skipping file due to conflict: " << original_path << " -> " << target_path << std::endl;
                    continue;
                case ResolutionStrategy::Abort:
                    std::cerr << "Error: Conflict detected, aborting operation: " << target_path << std::endl;
                    throw std::runtime_error("Conflict detected, operation aborted");
                case ResolutionStrategy::Overwrite:
                    // 允许覆盖，不做任何处理
                    break;
            }
        }
        
        // 记录已使用的路径
        path_counts[target_path.string()]++;
        
        resolved.push_back({original_path, target_path, is_conflict});
    }
    
    return resolved;
}

fs::path ConflictResolver::generateUniquePath(const fs::path& target_path) const {
    fs::path directory = target_path.parent_path();
    std::string filename = target_path.stem().string();
    std::string extension = target_path.extension().string();
    
    // 检查文件名是否已经包含 " (n)" 格式的编号
    std::regex number_regex(R"((.*) \((\d+)\))");
    std::smatch match;
    int counter = 1;
    
    if (std::regex_match(filename, match, number_regex)) {
        filename = match[1].str();
        counter = std::stoi(match[2].str()) + 1;
    }
    
    // 生成唯一路径
    fs::path unique_path;
    do {
        std::ostringstream oss;
        oss << filename << " (" << counter << ")" << extension;
        unique_path = directory / oss.str();
        counter++;
    } while (pathExists(unique_path));
    
    return unique_path;
}

bool ConflictResolver::pathExists(const fs::path& path) const {
    try {
        return fs::exists(path);
    } catch (const fs::filesystem_error& e) {
        std::cerr << "Error checking path existence: " << path << ": " << e.what() << std::endl;
        return false;
    }
}
