#ifndef OMNIRENAME_H
#define OMNIRENAME_H

#include <string>
#include <vector>
#include <memory>
#include <regex>
#include <filesystem>
#include <chrono>
#include <random>
#include <optional>
#include <functional>
#include <map>

namespace OmniRename {

// 前置声明
class FileScanner;
class RenameRule;
class RenameEngine;
class OperationLogger;

// 文件信息结构体
enum class FileAttribute {
    NORMAL = 0,
    READONLY = 1,
    HIDDEN = 2,
    SYSTEM = 4
};

struct FileInfo {
    std::filesystem::path originalPath;
    std::filesystem::path newPath;
    std::uintmax_t size;
    std::chrono::system_clock::time_point creationTime;
    std::chrono::system_clock::time_point lastWriteTime;
    std::chrono::system_clock::time_point lastAccessTime;
    FileAttribute attributes;
};

// 文件过滤器接口
class FileFilter {
public:
    virtual ~FileFilter() = default;
    virtual bool shouldInclude(const FileInfo& fileInfo) const = 0;
};

// 重命名规则接口
class RenameRule {
public:
    virtual ~RenameRule() = default;
    virtual std::string apply(const FileInfo& fileInfo, int counter) = 0;
    virtual std::string getName() const = 0;
};

// 冲突解决策略
enum class ConflictStrategy {
    SKIP,
    OVERWRITE,
    AUTO_RENAME,
    ABORT
};

// 重命名操作结果
enum class RenameResult {
    SUCCESS,
    SKIPPED,
    FAILED,
    CONFLICT
};

struct RenameOperation {
    FileInfo fileInfo;
    std::string newFileName;
    RenameResult result;
    std::string errorMessage;
};

// 主系统类
class OmniRenameSystem {
public:
    OmniRenameSystem();
    ~OmniRenameSystem();

    // 设置扫描参数
    void setBaseDirectory(const std::filesystem::path& directory);
    void setRecursive(bool recursive);
    void addFileFilter(std::shared_ptr<FileFilter> filter);

    // 添加重命名规则
    void addRenameRule(std::shared_ptr<RenameRule> rule);
    
    // 设置冲突解决策略
    void setConflictStrategy(ConflictStrategy strategy);

    // 扫描文件
    bool scanFiles();

    // 预演重命名操作
    std::vector<RenameOperation> previewRename();

    // 执行重命名操作
    bool executeRename();

    // 撤销最后一次重命名操作
    bool undoRename();

    // 导出操作日志
    bool exportLog(const std::filesystem::path& logPath);

    // 导出撤销脚本
    bool exportUndoScript(const std::filesystem::path& scriptPath);

private:
    std::shared_ptr<FileScanner> m_fileScanner;
    std::vector<std::shared_ptr<RenameRule>> m_renameRules;
    std::shared_ptr<RenameEngine> m_renameEngine;
    std::shared_ptr<OperationLogger> m_operationLogger;
    std::vector<FileInfo> m_scannedFiles;
    std::vector<RenameOperation> m_lastOperations;
    ConflictStrategy m_conflictStrategy;
};

} // namespace OmniRename

#endif // OMNIRENAME_H
