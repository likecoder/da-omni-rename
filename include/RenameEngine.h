#ifndef RENAMEENGINE_H
#define RENAMEENGINE_H

#include "OmniRename.h"
#include "RenameRules.h"

namespace OmniRename {

// 重命名引擎类
class RenameEngine {
public:
    RenameEngine();
    ~RenameEngine();

    // 设置参数
    void setConflictStrategy(ConflictStrategy strategy);
    void setCreateDirectories(bool create);
    void setPreviewOnly(bool preview);
    
    // 添加重命名规则
    void addRenameRule(std::shared_ptr<RenameRule> rule);
    void removeAllRules();

    // 执行重命名操作
    std::vector<RenameOperation> processFiles(const std::vector<FileInfo>& files);

    // 验证新文件名的安全性
    bool validateFileName(const std::string& fileName, std::string& errorMsg);
    
    // 清理文件名中的非法字符
    std::string sanitizeFileName(const std::string& fileName);
    
    // 检测文件名冲突
    std::optional<std::filesystem::path> detectConflict(const std::filesystem::path& targetPath, const FileInfo& currentFile);
    
    // 解决文件名冲突
    std::filesystem::path resolveConflict(const std::filesystem::path& targetPath, const FileInfo& currentFile);
    
    // 获取安全的文件扩展名
    std::string getSafeExtension(const std::string& fileName, bool preserveOriginal = true);

private:
    // 应用所有重命名规则
    std::string applyAllRules(const FileInfo& fileInfo, int counter);
    
    // 执行单个文件的重命名
    RenameOperation renameFile(const FileInfo& fileInfo, int counter);
    
    // 检查操作系统特定的文件名限制
    bool checkFileNameRestrictions(const std::string& fileName, std::string& errorMsg);
    
    // 创建必要的目录结构
    bool ensureDirectoryExists(const std::filesystem::path& directoryPath);
    
    // 处理路径重构
    std::filesystem::path handlePathReconstruction(const FileInfo& fileInfo, const std::string& processedName);

    std::vector<std::shared_ptr<RenameRule>> m_renameRules;
    ConflictStrategy m_conflictStrategy;
    bool m_createDirectories;
    bool m_previewOnly;
    
    // 操作系统保留的文件名和非法字符
    std::unordered_set<std::string> m_reservedNames;
    std::unordered_set<char> m_invalidChars;
};

// 操作记录器类
class OperationLogger {
public:
    OperationLogger();
    ~OperationLogger();

    // 记录操作
    void logOperation(const RenameOperation& operation);
    
    // 记录扫描信息
    void logScanInfo(size_t totalFiles, size_t matchedFiles, double scanTime);
    
    // 记录规则信息
    void logRules(const std::vector<std::shared_ptr<RenameRule>>& rules);
    
    // 导出日志
    bool exportToFile(const std::filesystem::path& logPath);
    
    // 生成撤销脚本
    bool generateUndoScript(const std::filesystem::path& scriptPath);
    
    // 清空日志
    void clearLog();
    
    // 获取最后一次操作的记录
    std::vector<RenameOperation> getLastOperations() const;

private:
    // 格式化时间戳
    std::string formatTimestamp(const std::chrono::system_clock::time_point& time);
    
    // 生成HTML格式的日志
    bool exportHTML(const std::filesystem::path& logPath);
    
    // 生成文本格式的日志
    bool exportText(const std::filesystem::path& logPath);
    
    // 生成Windows批处理撤销脚本
    bool generateWindowsUndoScript(const std::filesystem::path& scriptPath);
    
    // 生成Shell撤销脚本
    bool generateShellUndoScript(const std::filesystem::path& scriptPath);

    std::vector<RenameOperation> m_operations;
    std::vector<std::string> m_scanLogs;
    std::vector<std::string> m_ruleLogs;
    std::chrono::system_clock::time_point m_logStartTime;
};

// 撤销管理器类
class UndoManager {
public:
    UndoManager();
    ~UndoManager();

    // 记录操作批次
    void recordBatch(const std::vector<RenameOperation>& operations);
    
    // 撤销最后一批操作
    bool undoLastBatch();
    
    // 检查是否可以撤销
    bool canUndo() const;
    
    // 获取撤销历史信息
    std::vector<std::string> getUndoHistory() const;
    
    // 清空撤销历史
    void clearHistory();

private:
    // 执行单个撤销操作
    bool undoOperation(const RenameOperation& operation);

    std::vector<std::vector<RenameOperation>> m_undoStack;
    std::shared_ptr<OperationLogger> m_logger;
};

} // namespace OmniRename

#endif // RENAMEENGINE_H
