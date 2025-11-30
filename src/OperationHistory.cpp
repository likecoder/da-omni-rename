#include "OperationHistory.h"
#include <iostream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

OperationHistory::OperationHistory() {
}

void OperationHistory::addRecord(const OperationRecord& record) {
    records_.push_back(record);
}

void OperationHistory::addRecords(const std::vector<OperationRecord>& records) {
    records_.insert(records_.end(), records.begin(), records.end());
}

void OperationHistory::previewOperations(const std::vector<OperationRecord>& records) const {
    std::cout << "=== Operation Preview ===" << std::endl;
    std::cout << std::setw(60) << std::left << "Original Path" << " -> " << "New Path" << std::endl;
    std::cout << std::string(120, '-') << std::endl;
    
    for (const auto& record : records) {
        std::cout << std::setw(60) << std::left << record.original_path.string() << " -> " << record.new_path.string() << std::endl;
    }
    
    std::cout << std::string(120, '-') << std::endl;
    std::cout << "Total operations: " << records.size() << std::endl;
}

bool OperationHistory::saveLog(const fs::path& log_file) const {
    try {
        std::ofstream out_file(log_file);
        if (!out_file.is_open()) {
            std::cerr << "Error: Could not open log file for writing: " << log_file << std::endl;
            return false;
        }
        
        out_file << "OmniRename Operation Log" << std::endl;
        std::time_t now = std::time(nullptr);
        out_file << "Generated on: " << std::put_time(std::localtime(&now), "%Y-%m-%d %H:%M:%S") << std::endl;
        out_file << std::string(80, '-') << std::endl;
        
        for (const auto& record : records_) {
            std::time_t tt = std::chrono::system_clock::to_time_t(record.timestamp);
            out_file << std::put_time(std::localtime(&tt), "%Y-%m-%d %H:%M:%S") << ": ";
            out_file << record.original_path.string() << " -> " << record.new_path.string() << std::endl;
        }
        
        out_file.close();
        std::cout << "Log saved successfully: " << log_file << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error saving log: " << e.what() << std::endl;
        return false;
    }
}

bool OperationHistory::loadLog(const fs::path& log_file) {
    try {
        std::ifstream in_file(log_file);
        if (!in_file.is_open()) {
            std::cerr << "Error: Could not open log file for reading: " << log_file << std::endl;
            return false;
        }
        
        records_.clear();
        std::string line;
        
        // 跳过前几行标题
        while (std::getline(in_file, line)) {
            if (line.find("-") != std::string::npos && line.size() >= 80) {
                break;
            }
        }
        
        // 读取操作记录
        while (std::getline(in_file, line)) {
            if (line.empty()) {
                continue;
            }
            
            // 解析时间戳
            size_t colon_pos = line.find(": ");
            if (colon_pos == std::string::npos) {
                continue;
            }
            
            std::string time_str = line.substr(0, colon_pos);
            std::string path_str = line.substr(colon_pos + 2);
            
            // 解析原始路径和新路径
            size_t arrow_pos = path_str.find(" -> ");
            if (arrow_pos == std::string::npos) {
                continue;
            }
            
            std::string original_path_str = path_str.substr(0, arrow_pos);
            std::string new_path_str = path_str.substr(arrow_pos + 4);
            
            // 解析时间戳
            std::tm tm = {};
            std::istringstream iss(time_str);
            iss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
            
            if (iss.fail()) {
                continue;
            }
            
            std::time_t tt = std::mktime(&tm);
            std::chrono::system_clock::time_point timestamp = std::chrono::system_clock::from_time_t(tt);
            
            // 添加到记录
            records_.push_back({fs::path(original_path_str), fs::path(new_path_str), timestamp});
        }
        
        in_file.close();
        std::cout << "Log loaded successfully: " << log_file << std::endl;
        std::cout << "Total records: " << records_.size() << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error loading log: " << e.what() << std::endl;
        return false;
    }
}

bool OperationHistory::undoOperations() {
    if (records_.empty()) {
        std::cout << "No operations to undo." << std::endl;
        return true;
    }
    
    std::cout << "=== Undoing Operations ===" << std::endl;
    
    // 按时间倒序撤销
    for (auto it = records_.rbegin(); it != records_.rend(); ++it) {
        const OperationRecord& record = *it;
        
        try {
            // 检查原始路径是否已经存在
            if (fs::exists(record.original_path)) {
                std::cerr << "Error undoing: Original path already exists: " << record.original_path << std::endl;
                continue;
            }
            
            // 检查新路径是否存在
            if (!fs::exists(record.new_path)) {
                std::cerr << "Error undoing: New path does not exist: " << record.new_path << std::endl;
                continue;
            }
            
            // 执行重命名
            fs::rename(record.new_path, record.original_path);
            std::cout << "Undone: " << record.new_path << " -> " << record.original_path << std::endl;
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error undoing operation: " << e.what() << std::endl;
            return false;
        }
    }
    
    // 清空记录
    records_.clear();
    std::cout << "All operations undone successfully." << std::endl;
    return true;
}

const std::vector<OperationHistory::OperationRecord>& OperationHistory::getRecords() const {
    return records_;
}

std::string OperationHistory::generateLogFileName() const {
    std::ostringstream oss;
    std::time_t now = std::time(nullptr);
    oss << "omni_rename_log_" << std::put_time(std::localtime(&now), "%Y%m%d_%H%M%S") << ".txt";
    return oss.str();
}
