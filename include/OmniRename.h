#pragma once

#include <filesystem>
#include <vector>
#include <string>
#include <memory>

#include "FileScanner.h"
#include "StringEditor.h"
#include "NamingRule.h"
#include "ConflictResolver.h"
#include "OperationHistory.h"

namespace fs = std::filesystem;

class OmniRename {
public:
    OmniRename();
    
    // 设置扫描参数
    void setScanParameters(const fs::path& root_dir, bool recursive = true);
    
    // 设置过滤选项
    void setFilterOptions(const FileScanner::FilterOptions& options);
    
    // 设置冲突解决策略
    void setConflictResolutionStrategy(ConflictResolver::ResolutionStrategy strategy);
    
    // 添加字符串编辑操作
    using EditOperation = std::function<std::string(const std::string&)>;
    void addEditOperation(const EditOperation& operation);
    
    // 执行重命名操作
    bool execute();
    
    // 预览重命名操作
    void preview() const;
    
    // 撤销最后一次重命名操作
    bool undo();
    
    // 保存操作日志
    bool saveLog(const fs::path& log_file) const;
    
    // 加载操作日志
    bool loadLog(const fs::path& log_file);
    
private:
    // 扫描文件
    std::vector<fs::path> scanFiles() const;
    
    // 应用所有编辑操作到文件名
    std::string applyEditOperations(const std::string& file_name) const;
    
    // 构建重命名对
    std::vector<std::pair<fs::path, fs::path>> buildRenamePairs(const std::vector<fs::path>& files) const;
    
    // 执行实际的文件重命名
    bool performRename(const std::vector<ConflictResolver::ConflictInfo>& resolved_conflicts);
    
    // 成员变量
    fs::path root_dir_;
    bool recursive_ = true;
    FileScanner::FilterOptions filter_options_;
    ConflictResolver::ResolutionStrategy conflict_strategy_ = ConflictResolver::ResolutionStrategy::RenameCopy;
    std::vector<EditOperation> edit_operations_;
    std::unique_ptr<OperationHistory> operation_history_;
};
