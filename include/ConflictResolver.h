#pragma once

#include <filesystem>
#include <vector>
#include <string>
#include <unordered_map>

namespace fs = std::filesystem;

class ConflictResolver {
public:
    enum class ResolutionStrategy {
        RenameCopy,    // 自动重命名副本（如 "file (1).txt"）
        Skip,          // 跳过冲突文件
        Abort,         // 报错中断
        Overwrite      // 覆盖现有文件（不推荐）
    };

    struct ConflictInfo {
        fs::path original_path;
        fs::path target_path;
        bool is_conflict = false;
    };

    ConflictResolver(ResolutionStrategy strategy = ResolutionStrategy::RenameCopy);
    
    // 设置冲突解决策略
    void setResolutionStrategy(ResolutionStrategy strategy);
    
    // 检测并解决冲突
    std::vector<ConflictInfo> resolveConflicts(const std::vector<std::pair<fs::path, fs::path>>& rename_pairs);
    
private:
    ResolutionStrategy strategy_;
    
    // 生成唯一的目标路径
    fs::path generateUniquePath(const fs::path& target_path) const;
    
    // 检查路径是否存在
    bool pathExists(const fs::path& path) const;
};
