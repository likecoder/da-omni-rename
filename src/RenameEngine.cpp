#include "RenameEngine.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <set>

namespace OmniRename {

RenameEngine::RenameEngine()
    : m_conflictStrategy(ConflictStrategy::AUTO_RENAME)
    , m_createDirectories(true)
    , m_previewOnly(false)
{
    // 初始化操作系统保留的文件名
    m_reservedNames = {
        "CON", "PRN", "AUX", "NUL", 
        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
    };
    
    // 初始化非法字符
    m_invalidChars = { '<', '>', ':', '"', '/', '\\', '|', '?', '*' };
}

RenameEngine::~RenameEngine()
{
}

void RenameEngine::setConflictStrategy(ConflictStrategy strategy)
{
    m_conflictStrategy = strategy;
}

void RenameEngine::setCreateDirectories(bool create)
{
    m_createDirectories = create;
}

void RenameEngine::setPreviewOnly(bool preview)
{
    m_previewOnly = preview;
}

void RenameEngine::addRenameRule(std::shared_ptr<RenameRule> rule)
{
    m_renameRules.push_back(rule);
}

void RenameEngine::removeAllRules()
{
    m_renameRules.clear();
}

std::vector<RenameOperation> RenameEngine::processFiles(const std::vector<FileInfo>& files)
{
    std::vector<RenameOperation> operations;
    operations.reserve(files.size());
    
    // 存储所有目标路径，用于检测潜在的冲突
    std::set<std::filesystem::path> targetPaths;
    
    for (size_t i = 0; i < files.size(); ++i) {
        RenameOperation op = renameFile(files[i], static_cast<int>(i));
        operations.push_back(op);
        
        // 如果操作成功，记录目标路径
        if (op.result == RenameResult::SUCCESS && !m_previewOnly) {
            targetPaths.insert(op.fileInfo.newPath);
        }
    }
    
    return operations;
}

bool RenameEngine::validateFileName(const std::string& fileName, std::string& errorMsg)
{
    // 检查文件名长度
    if (fileName.empty()) {
        errorMsg = "文件名不能为空";
        return false;
    }
    
    // 检查文件名长度限制（Windows通常限制为260个字符的完整路径）
    if (fileName.length() > 255) {
        errorMsg = "文件名过长";
        return false;
    }
    
    // 检查是否包含非法字符
    for (char c : fileName) {
        if (m_invalidChars.find(c) != m_invalidChars.end()) {
            errorMsg = "文件名包含非法字符";
            return false;
        }
    }
    
    // 检查是否是保留文件名
    std::string baseName = std::filesystem::path(fileName).stem().string();
    if (m_reservedNames.find(baseName) != m_reservedNames.end()) {
        errorMsg = "文件名是系统保留名称";
        return false;
    }
    
    // 检查文件名限制
    return checkFileNameRestrictions(fileName, errorMsg);
}

std::string RenameEngine::sanitizeFileName(const std::string& fileName)
{
    std::string sanitized = fileName;
    
    // 替换非法字符为下划线
    for (char& c : sanitized) {
        if (m_invalidChars.find(c) != m_invalidChars.end()) {
            c = '_';
        }
    }
    
    // 检查并修改保留文件名
    std::filesystem::path path(sanitized);
    std::string baseName = path.stem().string();
    
    if (m_reservedNames.find(baseName) != m_reservedNames.end()) {
        // 添加下划线到保留文件名
        sanitized = baseName + "_" + path.extension().string();
    }
    
    // 确保文件名不为空
    if (sanitized.empty()) {
        sanitized = "unnamed";
    }
    
    // 限制文件名长度
    if (sanitized.length() > 255) {
        std::string ext = path.extension().string();
        size_t maxStemLength = 255 - ext.length();
        sanitized = baseName.substr(0, maxStemLength) + ext;
    }
    
    return sanitized;
}

std::optional<std::filesystem::path> RenameEngine::detectConflict(const std::filesystem::path& targetPath, const FileInfo& currentFile)
{
    try {
        if (std::filesystem::exists(targetPath)) {
            // 检查是否是同一个文件（通过路径比较）
            if (std::filesystem::equivalent(targetPath, currentFile.originalPath)) {
                return std::nullopt; // 相同文件，不算冲突
            }
            return targetPath;
        }
    } catch (const std::filesystem::filesystem_error&) {
        // 如果无法检查文件是否存在，假设存在冲突
        return targetPath;
    }
    
    return std::nullopt;
}

std::filesystem::path RenameEngine::resolveConflict(const std::filesystem::path& targetPath, const FileInfo& currentFile)
{
    switch (m_conflictStrategy) {
        case ConflictStrategy::SKIP:
            throw std::runtime_error("跳过冲突文件");
        case ConflictStrategy::OVERWRITE:
            return targetPath; // 直接返回原路径，准备覆盖
        case ConflictStrategy::AUTO_RENAME:
            {
                // 自动重命名：添加数字后缀
                std::string baseName = targetPath.stem().string();
                std::string extension = targetPath.extension().string();
                std::filesystem::path directory = targetPath.parent_path();
                
                int counter = 1;
                std::filesystem::path newPath;
                
                do {
                    std::ostringstream oss;
                    oss << baseName << " (" << counter << ")" << extension;
                    newPath = directory / oss.str();
                    counter++;
                } while (std::filesystem::exists(newPath));
                
                return newPath;
            }
        case ConflictStrategy::ABORT:
            throw std::runtime_error("检测到文件名冲突，操作已中止");
        default:
            throw std::runtime_error("未知的冲突解决策略");
    }
}

std::string RenameEngine::getSafeExtension(const std::string& fileName, bool preserveOriginal)
{
    std::filesystem::path path(fileName);
    std::string extension = path.extension().string();
    
    if (extension.empty() && preserveOriginal) {
        // 如果没有扩展名但需要保留原始扩展名，则返回空
        return "";
    }
    
    return extension;
}

std::string RenameEngine::applyAllRules(const FileInfo& fileInfo, int counter)
{
    std::string result = fileInfo.originalPath.filename().string();
    
    for (const auto& rule : m_renameRules) {
        FileInfo tempInfo = fileInfo;
        tempInfo.originalPath = result;
        result = rule->apply(tempInfo, counter);
    }
    
    return result;
}

RenameOperation RenameEngine::renameFile(const FileInfo& fileInfo, int counter)
{
    RenameOperation op;
    op.fileInfo = fileInfo;
    
    try {
        // 应用所有重命名规则
        std::string newFileName = applyAllRules(fileInfo, counter);
        op.newFileName = newFileName;
        
        // 验证文件名安全性
        std::string errorMsg;
        if (!validateFileName(newFileName, errorMsg)) {
            // 清理文件名
            newFileName = sanitizeFileName(newFileName);
            op.newFileName = newFileName;
        }
        
        // 处理路径重构
        std::filesystem::path newPath = handlePathReconstruction(fileInfo, newFileName);
        op.fileInfo.newPath = newPath;
        
        // 检测冲突
        if (auto conflict = detectConflict(newPath, fileInfo)) {
            // 解决冲突
            try {
                newPath = resolveConflict(*conflict, fileInfo);
                op.fileInfo.newPath = newPath;
            } catch (const std::exception& e) {
                if (m_conflictStrategy == ConflictStrategy::SKIP) {
                    op.result = RenameResult::SKIPPED;
                    op.errorMessage = "文件已存在，已跳过";
                    return op;
                } else if (m_conflictStrategy == ConflictStrategy::ABORT) {
                    throw; // 重新抛出异常以中止整个操作
                }
            }
        }
        
        // 如果是预览模式，直接返回成功
        if (m_previewOnly) {
            op.result = RenameResult::SUCCESS;
            return op;
        }
        
        // 确保目标目录存在
        if (m_createDirectories && !newPath.parent_path().empty()) {
            ensureDirectoryExists(newPath.parent_path());
        }
        
        // 执行重命名
        std::filesystem::rename(fileInfo.originalPath, newPath);
        op.result = RenameResult::SUCCESS;
        
    } catch (const std::exception& e) {
        op.result = RenameResult::FAILED;
        op.errorMessage = e.what();
    }
    
    return op;
}

bool RenameEngine::checkFileNameRestrictions(const std::string& fileName, std::string& errorMsg)
{
    // 检查文件名是否以点号或空格结尾
    if (!fileName.empty()) {
        if (fileName.back() == '.' || fileName.back() == ' ') {
            errorMsg = "文件名不能以点号或空格结尾";
            return false;
        }
    }
    
    return true;
}

bool RenameEngine::ensureDirectoryExists(const std::filesystem::path& directoryPath)
{
    try {
        return std::filesystem::create_directories(directoryPath);
    } catch (const std::filesystem::filesystem_error&) {
        return false;
    }
}

std::filesystem::path RenameEngine::handlePathReconstruction(const FileInfo& fileInfo, const std::string& processedName)
{
    std::filesystem::path processedPath(processedName);
    
    // 检查是否包含路径分隔符
    if (processedPath.has_parent_path()) {
        // 路径重构情况
        std::filesystem::path baseDir = fileInfo.originalPath.parent_path();
        std::filesystem::path relativePath = processedPath;
        
        // 组合成完整路径
        return baseDir / relativePath;
    } else {
        // 仅文件名变更
        return fileInfo.originalPath.parent_path() / processedName;
    }
}

// OperationLogger 实现
OperationLogger::OperationLogger()
    : m_logStartTime(std::chrono::system_clock::now())
{
}

OperationLogger::~OperationLogger()
{
}

void OperationLogger::logOperation(const RenameOperation& operation)
{
    m_operations.push_back(operation);
}

void OperationLogger::logScanInfo(size_t totalFiles, size_t matchedFiles, double scanTime)
{
    std::ostringstream oss;
    oss << "扫描信息: 总共扫描 " << totalFiles << " 个文件, 匹配 " << matchedFiles 
        << " 个文件, 耗时 " << scanTime << " 秒";
    m_scanLogs.push_back(oss.str());
}

void OperationLogger::logRules(const std::vector<std::shared_ptr<RenameRule>>& rules)
{
    std::ostringstream oss;
    oss << "应用的规则: ";
    for (size_t i = 0; i < rules.size(); ++i) {
        oss << (i > 0 ? ", " : "") << rules[i]->getName();
    }
    m_ruleLogs.push_back(oss.str());
}

bool OperationLogger::exportToFile(const std::filesystem::path& logPath)
{
    // 根据文件扩展名决定导出格式
    std::string ext = logPath.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == ".html") {
        return exportHTML(logPath);
    } else {
        return exportText(logPath);
    }
}

bool OperationLogger::generateUndoScript(const std::filesystem::path& scriptPath)
{
    std::string ext = scriptPath.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == ".bat") {
        return generateWindowsUndoScript(scriptPath);
    } else {
        return generateShellUndoScript(scriptPath);
    }
}

void OperationLogger::clearLog()
{
    m_operations.clear();
    m_scanLogs.clear();
    m_ruleLogs.clear();
    m_logStartTime = std::chrono::system_clock::now();
}

std::vector<RenameOperation> OperationLogger::getLastOperations() const
{
    return m_operations;
}

std::string OperationLogger::formatTimestamp(const std::chrono::system_clock::time_point& time)
{
    std::time_t time_t = std::chrono::system_clock::to_time_t(time);
    std::tm localTime;
    
#if defined(_WIN32)
    localtime_s(&localTime, &time_t);
#else
    localtime_r(&time_t, &localTime);
#endif
    
    char buffer[100];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &localTime);
    
    return std::string(buffer);
}

bool OperationLogger::exportHTML(const std::filesystem::path& logPath)
{
    try {
        std::ofstream file(logPath);
        if (!file.is_open()) {
            return false;
        }
        
        file << "<!DOCTYPE html>\n";
        file << "<html>\n";
        file << "<head>\n";
        file << "<title>OmniRename 操作日志</title>\n";
        file << "<style>\n";
        file << "body { font-family: Arial, sans-serif; margin: 20px; }\n";
        file << "h1, h2 { color: #333; }\n";
        file << "table { border-collapse: collapse; width: 100%; margin-top: 20px; }\n";
        file << "th, td { border: 1px solid #ddd; padding: 8px; text-align: left; }\n";
        file << "th { background-color: #f2f2f2; }\n";
        file << ".success { color: green; }\n";
        file << ".failed { color: red; }\n";
        file << ".skipped { color: orange; }\n";
        file << "</style>\n";
        file << "</head>\n";
        file << "<body>\n";
        file << "<h1>OmniRename 操作日志</h1>\n";
        file << "<p>生成时间: " << formatTimestamp(std::chrono::system_clock::now()) << "</p>\n";
        
        // 输出扫描信息
        for (const auto& log : m_scanLogs) {
            file << "<p>" << log << "</p>\n";
        }
        
        // 输出规则信息
        for (const auto& log : m_ruleLogs) {
            file << "<p>" << log << "</p>\n";
        }
        
        // 输出操作表格
        file << "<h2>重命名操作详情</h2>\n";
        file << "<table>\n";
        file << "<tr><th>原始文件</th><th>新文件</th><th>状态</th><th>错误信息</th></tr>\n";
        
        for (const auto& op : m_operations) {
            std::string statusClass;
            std::string statusText;
            
            switch (op.result) {
                case RenameResult::SUCCESS:
                    statusClass = "success";
                    statusText = "成功";
                    break;
                case RenameResult::FAILED:
                    statusClass = "failed";
                    statusText = "失败";
                    break;
                case RenameResult::SKIPPED:
                    statusClass = "skipped";
                    statusText = "已跳过";
                    break;
                case RenameResult::CONFLICT:
                    statusClass = "failed";
                    statusText = "冲突";
                    break;
            }
            
            file << "<tr>";
            file << "<td>" << op.fileInfo.originalPath.string() << "</td>";
            file << "<td>" << op.fileInfo.newPath.string() << "</td>";
            file << "<td class=\"" << statusClass << "\">" << statusText << "</td>";
            file << "<td>" << op.errorMessage << "</td>";
            file << "</tr>\n";
        }
        
        file << "</table>\n";
        file << "</body>\n";
        file << "</html>\n";
        
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool OperationLogger::exportText(const std::filesystem::path& logPath)
{
    try {
        std::ofstream file(logPath);
        if (!file.is_open()) {
            return false;
        }
        
        file << "===== OmniRename 操作日志 =====\n";
        file << "生成时间: " << formatTimestamp(std::chrono::system_clock::now()) << "\n\n";
        
        // 输出扫描信息
        for (const auto& log : m_scanLogs) {
            file << log << "\n";
        }
        file << "\n";
        
        // 输出规则信息
        for (const auto& log : m_ruleLogs) {
            file << log << "\n";
        }
        file << "\n";
        
        // 输出操作详情
        file << "重命名操作详情:\n";
        file << "------------------------------------------------------------\n";
        file << "状态 | 原始文件 -> 新文件\n";
        file << "------------------------------------------------------------\n";
        
        for (const auto& op : m_operations) {
            std::string statusText;
            
            switch (op.result) {
                case RenameResult::SUCCESS:
                    statusText = "[成功]";
                    break;
                case RenameResult::FAILED:
                    statusText = "[失败]";
                    break;
                case RenameResult::SKIPPED:
                    statusText = "[跳过]";
                    break;
                case RenameResult::CONFLICT:
                    statusText = "[冲突]";
                    break;
            }
            
            file << statusText << " " << op.fileInfo.originalPath.string() 
                 << " -> " << op.fileInfo.newPath.string() << "\n";
            
            if (!op.errorMessage.empty()) {
                file << "  错误: " << op.errorMessage << "\n";
            }
        }
        
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool OperationLogger::generateWindowsUndoScript(const std::filesystem::path& scriptPath)
{
    try {
        std::ofstream file(scriptPath);
        if (!file.is_open()) {
            return false;
        }
        
        file << "@echo off\n";
        file << "echo OmniRename 撤销脚本\n";
        file << "echo 生成时间: " << formatTimestamp(std::chrono::system_clock::now()) << "\n";
        file << "echo.\n";
        file << "echo 正在撤销重命名操作...\n";
        file << "echo.\n";
        
        // 生成撤销命令（反向顺序）
        for (auto it = m_operations.rbegin(); it != m_operations.rend(); ++it) {
            const auto& op = *it;
            
            if (op.result == RenameResult::SUCCESS) {
                // 使用引号包裹路径，处理包含空格的路径
                std::string newPath = op.fileInfo.newPath.string();
                std::string originalPath = op.fileInfo.originalPath.string();
                
                // 替换反斜杠为双反斜杠以在批处理中正确处理
                std::replace(newPath.begin(), newPath.end(), '\\', '/');
                std::replace(originalPath.begin(), originalPath.end(), '\\', '/');
                
                file << "if exist \"" << newPath << "\" (\n";
                file << "  echo 恢复: " << op.fileInfo.newPath.filename().string() << " -> " 
                     << op.fileInfo.originalPath.filename().string() << "\n";
                file << "  rename \"" << newPath << "\" \"" 
                     << op.fileInfo.originalPath.filename().string() << "\"\n";
                file << ") else (\n";
                file << "  echo 警告: 文件不存在，跳过: " << newPath << "\n";
                file << ")\n";
                file << "\n";
            }
        }
        
        file << "echo.\n";
        file << "echo 撤销操作完成。\n";
        file << "pause\n";
        
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool OperationLogger::generateShellUndoScript(const std::filesystem::path& scriptPath)
{
    try {
        std::ofstream file(scriptPath);
        if (!file.is_open()) {
            return false;
        }
        
        file << "#!/bin/bash\n";
        file << "echo 'OmniRename 撤销脚本'\n";
        file << "echo '生成时间: " << formatTimestamp(std::chrono::system_clock::now()) << "'\n";
        file << "echo\n";
        file << "echo '正在撤销重命名操作...'\n";
        file << "echo\n";
        
        // 生成撤销命令（反向顺序）
        for (auto it = m_operations.rbegin(); it != m_operations.rend(); ++it) {
            const auto& op = *it;
            
            if (op.result == RenameResult::SUCCESS) {
                std::string newPath = op.fileInfo.newPath.string();
                std::string originalPath = op.fileInfo.originalPath.string();
                
                file << "if [ -f \"$newPath\" ]; then\n";
                file << "  echo \"恢复: $(basename \"$newPath\") -> $(basename \"$originalPath\")\"\n";
                file << "  mv \"$newPath\" \"$originalPath\"\n";
                file << "else\n";
                file << "  echo \"警告: 文件不存在，跳过: $newPath\"\n";
                file << "fi\n";
                file << "\n";
            }
        }
        
        file << "echo\n";
        file << "echo '撤销操作完成。'\n";
        
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// UndoManager 实现
UndoManager::UndoManager()
    : m_logger(std::make_shared<OperationLogger>())
{
}

UndoManager::~UndoManager()
{
}

void UndoManager::recordBatch(const std::vector<RenameOperation>& operations)
{
    if (!operations.empty()) {
        m_undoStack.push_back(operations);
    }
}

bool UndoManager::undoLastBatch()
{
    if (m_undoStack.empty()) {
        return false;
    }
    
    const std::vector<RenameOperation>& lastBatch = m_undoStack.back();
    bool allSuccess = true;
    
    // 反向执行撤销操作
    for (auto it = lastBatch.rbegin(); it != lastBatch.rend(); ++it) {
        if (!undoOperation(*it)) {
            allSuccess = false;
        }
    }
    
    if (allSuccess) {
        m_undoStack.pop_back();
    }
    
    return allSuccess;
}

bool UndoManager::canUndo() const
{
    return !m_undoStack.empty();
}

std::vector<std::string> UndoManager::getUndoHistory() const
{
    std::vector<std::string> history;
    
    for (size_t i = 0; i < m_undoStack.size(); ++i) {
        const auto& batch = m_undoStack[i];
        std::ostringstream oss;
        oss << "批次 " << (i + 1) << ": " << batch.size() << " 个操作";
        history.push_back(oss.str());
    }
    
    return history;
}

void UndoManager::clearHistory()
{
    m_undoStack.clear();
}

bool UndoManager::undoOperation(const RenameOperation& operation)
{
    if (operation.result != RenameResult::SUCCESS) {
        return true; // 跳过未成功的操作
    }
    
    try {
        if (std::filesystem::exists(operation.fileInfo.newPath)) {
            std::filesystem::rename(operation.fileInfo.newPath, operation.fileInfo.originalPath);
            return true;
        }
    } catch (const std::filesystem::filesystem_error&) {
        // 记录撤销失败
        RenameOperation undoOp;
        undoOp.fileInfo = operation.fileInfo;
        std::swap(undoOp.fileInfo.originalPath, undoOp.fileInfo.newPath);
        undoOp.result = RenameResult::FAILED;
        m_logger->logOperation(undoOp);
    }
    
    return false;
}

} // namespace OmniRename
