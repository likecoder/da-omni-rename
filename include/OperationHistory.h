#pragma once

#include <filesystem>
#include <vector>
#include <string>
#include <chrono>
#include <fstream>

namespace fs = std::filesystem;

class OperationHistory {
public:
    struct OperationRecord {
        fs::path original_path;
        fs::path new_path;
        std::chrono::system_clock::time_point timestamp;
    };

    OperationHistory();
    
    // 添加操作记录
    void addRecord(const OperationRecord& record);
    
    // 添加批量操作记录
    void addRecords(const std::vector<OperationRecord>& records);
    
    // 预览操作（输出变更对照表）
    void previewOperations(const std::vector<OperationRecord>& records) const;
    
    // 保存操作日志到文件
    bool saveLog(const fs::path& log_file) const;
    
    // 从日志文件加载操作记录
    bool loadLog(const fs::path& log_file);
    
    // 执行撤销操作
    bool undoOperations();
    
    // 获取操作记录
    const std::vector<OperationRecord>& getRecords() const;
    
private:
    std::vector<OperationRecord> records_;
    
public:
    // 生成日志文件名
    std::string generateLogFileName() const;
};
