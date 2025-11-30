#include "OmniRename.h"
#include <iostream>
#include <memory>

namespace fs = std::filesystem;

OmniRename::OmniRename() {
    operation_history_ = std::make_unique<OperationHistory>();
}

void OmniRename::setScanParameters(const fs::path& root_dir, bool recursive) {
    root_dir_ = root_dir;
    recursive_ = recursive;
}

void OmniRename::setFilterOptions(const FileScanner::FilterOptions& options) {
    filter_options_ = options;
}

void OmniRename::setConflictResolutionStrategy(ConflictResolver::ResolutionStrategy strategy) {
    conflict_strategy_ = strategy;
}

void OmniRename::addEditOperation(const EditOperation& operation) {
    edit_operations_.push_back(operation);
}

bool OmniRename::execute() {
    try {
        // 1. 扫描文件
        std::vector<fs::path> files = scanFiles();
        if (files.empty()) {
            std::cout << "No files found matching the criteria." << std::endl;
            return true;
        }
        
        // 2. 构建重命名对
        std::vector<std::pair<fs::path, fs::path>> rename_pairs = buildRenamePairs(files);
        if (rename_pairs.empty()) {
            std::cout << "No files to rename." << std::endl;
            return true;
        }
        
        // 3. 解决冲突
        ConflictResolver resolver(conflict_strategy_);
        std::vector<ConflictResolver::ConflictInfo> resolved_conflicts = resolver.resolveConflicts(rename_pairs);
        
        // 4. 预览操作
        std::vector<OperationHistory::OperationRecord> records;
        for (const auto& conflict : resolved_conflicts) {
            records.push_back({conflict.original_path, conflict.target_path, std::chrono::system_clock::now()});
        }
        operation_history_->previewOperations(records);
        
        // 5. 确认操作
        std::cout << "\nDo you want to proceed with these operations? (y/N): ";
        std::string response;
        std::getline(std::cin, response);
        
        if (response != "y" && response != "Y") {
            std::cout << "Operation canceled by user." << std::endl;
            return true;
        }
        
        // 6. 执行重命名
        if (!performRename(resolved_conflicts)) {
            return false;
        }
        
        // 7. 保存操作记录
        operation_history_->addRecords(records);
        
        // 8. 保存日志
        std::string log_file_name = operation_history_->generateLogFileName();
        operation_history_->saveLog(log_file_name);
        
        std::cout << "\nRename operation completed successfully." << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error during rename operation: " << e.what() << std::endl;
        return false;
    }
}

void OmniRename::preview() const {
    try {
        // 1. 扫描文件
        std::vector<fs::path> files = scanFiles();
        if (files.empty()) {
            std::cout << "No files found matching the criteria." << std::endl;
            return;
        }
        
        // 2. 构建重命名对
        std::vector<std::pair<fs::path, fs::path>> rename_pairs = buildRenamePairs(files);
        if (rename_pairs.empty()) {
            std::cout << "No files to rename." << std::endl;
            return;
        }
        
        // 3. 解决冲突
        ConflictResolver resolver(conflict_strategy_);
        std::vector<ConflictResolver::ConflictInfo> resolved_conflicts = resolver.resolveConflicts(rename_pairs);
        
        // 4. 预览操作
        std::vector<OperationHistory::OperationRecord> records;
        for (const auto& conflict : resolved_conflicts) {
            records.push_back({conflict.original_path, conflict.target_path, std::chrono::system_clock::now()});
        }
        operation_history_->previewOperations(records);
    } catch (const std::exception& e) {
        std::cerr << "Error during preview: " << e.what() << std::endl;
    }
}

bool OmniRename::undo() {
    return operation_history_->undoOperations();
}

bool OmniRename::saveLog(const fs::path& log_file) const {
    return operation_history_->saveLog(log_file);
}

bool OmniRename::loadLog(const fs::path& log_file) {
    return operation_history_->loadLog(log_file);
}

std::vector<fs::path> OmniRename::scanFiles() const {
    FileScanner scanner(root_dir_, recursive_);
    scanner.setFilterOptions(filter_options_);
    return scanner.scan();
}

std::string OmniRename::applyEditOperations(const std::string& file_name) const {
    std::string result = file_name;
    
    for (const EditOperation& operation : edit_operations_) {
        result = operation(result);
    }
    
    // 清理文件名
    result = NamingRule::sanitizeFileName(result);
    
    return result;
}

std::vector<std::pair<fs::path, fs::path>> OmniRename::buildRenamePairs(const std::vector<fs::path>& files) const {
    std::vector<std::pair<fs::path, fs::path>> rename_pairs;
    
    for (const fs::path& file_path : files) {
        std::string original_file_name = file_path.filename().string();
        std::string new_file_name = applyEditOperations(original_file_name);
        
        if (new_file_name.empty() || new_file_name == original_file_name) {
            continue;
        }
        
        fs::path new_file_path = file_path.parent_path() / new_file_name;
        rename_pairs.emplace_back(file_path, new_file_path);
    }
    
    return rename_pairs;
}

bool OmniRename::performRename(const std::vector<ConflictResolver::ConflictInfo>& resolved_conflicts) {
    for (const auto& conflict : resolved_conflicts) {
        try {
            const fs::path& original_path = conflict.original_path;
            const fs::path& target_path = conflict.target_path;
            
            // 确保目标目录存在
            fs::create_directories(target_path.parent_path());
            
            // 执行重命名
            fs::rename(original_path, target_path);
            std::cout << "Renamed: " << original_path << " -> " << target_path << std::endl;
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error renaming file: " << e.what() << std::endl;
            return false;
        }
    }
    
    return true;
}
