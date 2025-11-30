#include "OmniRename.h"
#include "FileScanner.h"
#include "RenameEngine.h"

namespace OmniRename {

OmniRenameSystem::OmniRenameSystem()
    : m_fileScanner(std::make_shared<FileScanner>())
    , m_renameEngine(std::make_shared<RenameEngine>())
    , m_operationLogger(std::make_shared<OperationLogger>())
    , m_conflictStrategy(ConflictStrategy::AUTO_RENAME)
{
}

OmniRenameSystem::~OmniRenameSystem()
{
}

void OmniRenameSystem::setBaseDirectory(const std::filesystem::path& directory)
{
    if (std::filesystem::exists(directory) && std::filesystem::is_directory(directory)) {
        m_fileScanner->setBaseDirectory(directory);
    }
}

void OmniRenameSystem::setRecursive(bool recursive)
{
    m_fileScanner->setRecursive(recursive);
}

void OmniRenameSystem::addFileFilter(std::shared_ptr<FileFilter> filter)
{
    m_fileScanner->addFilter(filter);
}

void OmniRenameSystem::addRenameRule(std::shared_ptr<RenameRule> rule)
{
    m_renameRules.push_back(rule);
    m_renameEngine->addRenameRule(rule);
}

void OmniRenameSystem::setConflictStrategy(ConflictStrategy strategy)
{
    m_conflictStrategy = strategy;
    m_renameEngine->setConflictStrategy(strategy);
}

bool OmniRenameSystem::scanFiles()
{
    m_scannedFiles = m_fileScanner->scan();
    
    // 记录扫描信息
    m_operationLogger->logScanInfo(
        m_fileScanner->getTotalFilesScanned(),
        m_fileScanner->getTotalFilesMatched(),
        m_fileScanner->getScanTimeSeconds()
    );
    
    m_operationLogger->logRules(m_renameRules);
    
    return !m_scannedFiles.empty();
}

std::vector<RenameOperation> OmniRenameSystem::previewRename()
{
    // 设置为预览模式
    m_renameEngine->setPreviewOnly(true);
    
    // 执行预览
    std::vector<RenameOperation> previewOperations = m_renameEngine->processFiles(m_scannedFiles);
    
    // 恢复正常模式
    m_renameEngine->setPreviewOnly(false);
    
    return previewOperations;
}

bool OmniRenameSystem::executeRename()
{
    // 执行重命名
    m_lastOperations = m_renameEngine->processFiles(m_scannedFiles);
    
    // 记录操作
    for (const auto& operation : m_lastOperations) {
        m_operationLogger->logOperation(operation);
    }
    
    // 检查是否有成功的操作
    bool hasSuccess = false;
    for (const auto& operation : m_lastOperations) {
        if (operation.result == RenameResult::SUCCESS) {
            hasSuccess = true;
            break;
        }
    }
    
    return hasSuccess;
}

bool OmniRenameSystem::undoRename()
{
    if (m_lastOperations.empty()) {
        return false;
    }
    
    // 构建撤销操作
    bool allUndoSuccess = true;
    
    for (auto it = m_lastOperations.rbegin(); it != m_lastOperations.rend(); ++it) {
        const auto& operation = *it;
        
        if (operation.result == RenameResult::SUCCESS) {
            try {
                // 尝试恢复原始文件名
                if (std::filesystem::exists(operation.fileInfo.newPath)) {
                    std::filesystem::rename(operation.fileInfo.newPath, operation.fileInfo.originalPath);
                }
            } catch (const std::filesystem::filesystem_error& e) {
                allUndoSuccess = false;
                // 记录撤销失败的操作
                RenameOperation undoOperation;
                undoOperation.fileInfo = operation.fileInfo;
                std::swap(undoOperation.fileInfo.originalPath, undoOperation.fileInfo.newPath);
                undoOperation.result = RenameResult::FAILED;
                undoOperation.errorMessage = e.what();
                m_operationLogger->logOperation(undoOperation);
            }
        }
    }
    
    // 清空最后操作记录
    m_lastOperations.clear();
    
    return allUndoSuccess;
}

bool OmniRenameSystem::exportLog(const std::filesystem::path& logPath)
{
    return m_operationLogger->exportToFile(logPath);
}

bool OmniRenameSystem::exportUndoScript(const std::filesystem::path& scriptPath)
{
    return m_operationLogger->generateUndoScript(scriptPath);
}

} // namespace OmniRename
