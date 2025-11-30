#include "OmniRename.h"
#include "FileScanner.h"
#include "RenameRules.h"
#include "RenameEngine.h"
#include <iostream>
#include <iomanip>
#include <limits>

using namespace OmniRename;

void printHeader()
{
    std::cout << "==========================================" << std::endl;
    std::cout << "          OmniRename 批量文件重命名系统          " << std::endl;
    std::cout << "==========================================" << std::endl;
    std::cout << "支持高级文件扫描、复杂重命名规则和安全操作" << std::endl;
    std::cout << "==========================================" << std::endl;
}

void printMenu()
{
    std::cout << "\n请选择操作: " << std::endl;
    std::cout << "1. 设置扫描目录" << std::endl;
    std::cout << "2. 添加文件过滤器" << std::endl;
    std::cout << "3. 添加重命名规则" << std::endl;
    std::cout << "4. 设置冲突解决策略" << std::endl;
    std::cout << "5. 扫描文件" << std::endl;
    std::cout << "6. 预览重命名结果" << std::endl;
    std::cout << "7. 执行重命名操作" << std::endl;
    std::cout << "8. 撤销最后一次操作" << std::endl;
    std::cout << "9. 导出操作日志" << std::endl;
    std::cout << "10. 导出撤销脚本" << std::endl;
    std::cout << "0. 退出程序" << std::endl;
    std::cout << "请输入选择 [0-10]: ";
}

void printRenameOperations(const std::vector<RenameOperation>& operations)
{
    std::cout << "\n重命名操作预览 (共 " << operations.size() << " 个文件):" << std::endl;
    std::cout << "-------------------------------------------------------------------" << std::endl;
    std::cout << std::left << std::setw(10) << "状态" << "原始文件名 -> 新文件名" << std::endl;
    std::cout << "-------------------------------------------------------------------" << std::endl;
    
    for (const auto& op : operations) {
        std::string status;
        
        switch (op.result) {
            case RenameResult::SUCCESS:
                status = "[成功]";
                break;
            case RenameResult::FAILED:
                status = "[失败]";
                break;
            case RenameResult::SKIPPED:
                status = "[跳过]";
                break;
            case RenameResult::CONFLICT:
                status = "[冲突]";
                break;
        }
        
        std::cout << std::left << std::setw(10) << status 
                  << op.fileInfo.originalPath.filename().string() 
                  << " -> " << op.fileInfo.newPath.filename().string() << std::endl;
        
        if (!op.errorMessage.empty()) {
            std::cout << "      错误: " << op.errorMessage << std::endl;
        }
    }
    
    std::cout << "-------------------------------------------------------------------" << std::endl;
}

void addFileFilters(OmniRenameSystem& system)
{
    while (true) {
        std::cout << "\n选择过滤器类型: " << std::endl;
        std::cout << "1. 扩展名过滤器" << std::endl;
        std::cout << "2. 文件大小过滤器" << std::endl;
        std::cout << "3. 文件名过滤器" << std::endl;
        std::cout << "4. 正则表达式过滤器" << std::endl;
        std::cout << "0. 返回主菜单" << std::endl;
        std::cout << "请输入选择 [0-4]: ";
        
        int choice;
        std::cin >> choice;
        
        if (choice == 0) break;
        
        switch (choice) {
            case 1: {
                std::cout << "输入要包含的文件扩展名 (以逗号分隔，如: jpg,png,gif): ";
                std::cin.ignore();
                std::string extensionsInput;
                std::getline(std::cin, extensionsInput);
                
                std::vector<std::string> extensions;
                size_t pos = 0;
                while ((pos = extensionsInput.find(',')) != std::string::npos) {
                    std::string ext = extensionsInput.substr(0, pos);
                    // 移除空格
                    ext.erase(std::remove(ext.begin(), ext.end(), ' '), ext.end());
                    if (!ext.empty()) {
                        extensions.push_back(ext);
                    }
                    extensionsInput.erase(0, pos + 1);
                }
                // 添加最后一个扩展名
                extensionsInput.erase(std::remove(extensionsInput.begin(), extensionsInput.end(), ' '), extensionsInput.end());
                if (!extensionsInput.empty()) {
                    extensions.push_back(extensionsInput);
                }
                
                if (!extensions.empty()) {
                    system.addFileFilter(std::make_shared<ExtensionFilter>(extensions, false));
                    std::cout << "已添加扩展名过滤器。" << std::endl;
                }
                break;
            }
            case 2: {
                std::cout << "输入最小文件大小 (字节，0表示无限制): ";
                std::uintmax_t minSize;
                std::cin >> minSize;
                
                std::cout << "输入最大文件大小 (字节，0表示无限制): ";
                std::uintmax_t maxSize;
                std::cin >> maxSize;
                
                if (maxSize == 0) {
                    maxSize = std::numeric_limits<std::uintmax_t>::max();
                }
                
                system.addFileFilter(std::make_shared<SizeFilter>(minSize, maxSize));
                std::cout << "已添加文件大小过滤器。" << std::endl;
                break;
            }
            case 3: {
                std::cout << "输入文件名匹配模式: ";
                std::cin.ignore();
                std::string pattern;
                std::getline(std::cin, pattern);
                
                std::cout << "选择匹配类型: 1) 包含 2) 开头 3) 结尾 4) 完全匹配: ";
                int matchType;
                std::cin >> matchType;
                
                FilenameFilter::MatchType type;
                switch (matchType) {
                    case 1: type = FilenameFilter::MatchType::CONTAINS; break;
                    case 2: type = FilenameFilter::MatchType::STARTS_WITH; break;
                    case 3: type = FilenameFilter::MatchType::ENDS_WITH; break;
                    case 4: type = FilenameFilter::MatchType::EQUALS; break;
                    default: type = FilenameFilter::MatchType::CONTAINS; break;
                }
                
                system.addFileFilter(std::make_shared<FilenameFilter>(pattern, type, false));
                std::cout << "已添加文件名过滤器。" << std::endl;
                break;
            }
            case 4: {
                std::cout << "输入正则表达式模式: ";
                std::cin.ignore();
                std::string regexPattern;
                std::getline(std::cin, regexPattern);
                
                try {
                    system.addFileFilter(std::make_shared<RegexFilter>(regexPattern, false));
                    std::cout << "已添加正则表达式过滤器。" << std::endl;
                } catch (const std::regex_error& e) {
                    std::cout << "正则表达式错误: " << e.what() << std::endl;
                }
                break;
            }
        }
    }
}

void addRenameRules(OmniRenameSystem& system)
{
    while (true) {
        std::cout << "\n选择重命名规则类型: " << std::endl;
        std::cout << "1. 插入文本" << std::endl;
        std::cout << "2. 删除文本" << std::endl;
        std::cout << "3. 替换文本" << std::endl;
        std::cout << "4. 大小写转换" << std::endl;
        std::cout << "5. 添加计数器" << std::endl;
        std::cout << "6. 添加时间戳" << std::endl;
        std::cout << "7. 生成随机字符串" << std::endl;
        std::cout << "0. 返回主菜单" << std::endl;
        std::cout << "请输入选择 [0-7]: ";
        
        int choice;
        std::cin >> choice;
        
        if (choice == 0) break;
        
        switch (choice) {
            case 1: {
                std::cout << "输入要插入的文本: ";
                std::cin.ignore();
                std::string text;
                std::getline(std::cin, text);
                
                std::cout << "选择插入位置: 1) 开头 2) 结尾 3) 扩展名前 4) 指定位置: ";
                int posChoice;
                std::cin >> posChoice;
                
                InsertTextRule::InsertPosition position;
                int index = 0;
                
                switch (posChoice) {
                    case 1: position = InsertTextRule::InsertPosition::BEGINNING; break;
                    case 2: position = InsertTextRule::InsertPosition::END; break;
                    case 3: position = InsertTextRule::InsertPosition::BEFORE_EXTENSION; break;
                    case 4:
                        position = InsertTextRule::InsertPosition::BEGINNING; // 默认值
                        std::cout << "输入插入位置索引: ";
                        std::cin >> index;
                        break;
                    default: position = InsertTextRule::InsertPosition::BEGINNING; break;
                }
                
                system.addRenameRule(std::make_shared<InsertTextRule>(text, position, index));
                std::cout << "已添加文本插入规则。" << std::endl;
                break;
            }
            case 2: {
                std::cout << "输入开始删除位置: ";
                int start;
                std::cin >> start;
                
                std::cout << "输入结束删除位置 (0表示到末尾): ";
                int end;
                std::cin >> end;
                
                if (end == 0) end = -1;
                
                system.addRenameRule(std::make_shared<DeleteTextRule>(start, end));
                std::cout << "已添加文本删除规则。" << std::endl;
                break;
            }
            case 3: {
                std::cout << "输入要查找的文本: ";
                std::cin.ignore();
                std::string search;
                std::getline(std::cin, search);
                
                std::cout << "输入要替换的文本: ";
                std::string replace;
                std::getline(std::cin, replace);
                
                system.addRenameRule(std::make_shared<ReplaceTextRule>(search, replace, ReplaceTextRule::ReplaceType::ALL, false));
                std::cout << "已添加文本替换规则。" << std::endl;
                break;
            }
            case 4: {
                std::cout << "选择大小写转换类型: 1) 大写 2) 小写 3) 首字母大写 4) 反转大小写: ";
                int caseChoice;
                std::cin >> caseChoice;
                
                CaseTransformation transformation;
                switch (caseChoice) {
                    case 1: transformation = CaseTransformation::UPPERCASE; break;
                    case 2: transformation = CaseTransformation::LOWERCASE; break;
                    case 3: transformation = CaseTransformation::TITLE_CASE; break;
                    case 4: transformation = CaseTransformation::INVERT_CASE; break;
                    default: transformation = CaseTransformation::LOWERCASE; break;
                }
                
                system.addRenameRule(std::make_shared<CaseTransformRule>(transformation));
                std::cout << "已添加大小写转换规则。" << std::endl;
                break;
            }
            case 5: {
                std::cout << "输入起始计数: ";
                int start;
                std::cin >> start;
                
                std::cout << "输入步长: ";
                int step;
                std::cin >> step;
                
                std::cout << "输入数字填充位数: ";
                int padding;
                std::cin >> padding;
                
                system.addRenameRule(std::make_shared<CounterRule>(start, step, padding));
                std::cout << "已添加计数器规则。" << std::endl;
                break;
            }
            case 6: {
                std::cout << "选择时间戳源: 1) 创建时间 2) 修改时间 3) 访问时间: ";
                int timeChoice;
                std::cin >> timeChoice;
                
                TimestampRule::TimestampSource source;
                switch (timeChoice) {
                    case 1: source = TimestampRule::TimestampSource::CREATION; break;
                    case 2: source = TimestampRule::TimestampSource::LAST_WRITE; break;
                    case 3: source = TimestampRule::TimestampSource::LAST_ACCESS; break;
                    default: source = TimestampRule::TimestampSource::LAST_WRITE; break;
                }
                
                std::cout << "输入时间格式 (默认: %Y%m%d_%H%M%S): ";
                std::cin.ignore();
                std::string format;
                std::getline(std::cin, format);
                
                if (format.empty()) {
                    format = "%Y%m%d_%H%M%S";
                }
                
                system.addRenameRule(std::make_shared<TimestampRule>(source, format));
                std::cout << "已添加时间戳规则。" << std::endl;
                break;
            }
            case 7: {
                std::cout << "输入随机字符串长度: ";
                size_t length;
                std::cin >> length;
                
                system.addRenameRule(std::make_shared<RandomStringRule>(length, RandomStringRule::CharacterSet::ALPHA_NUMERIC));
                std::cout << "已添加随机字符串生成规则。" << std::endl;
                break;
            }
        }
    }
}

int main()
{
    printHeader();
    
    OmniRenameSystem system;
    bool isScanned = false;
    std::filesystem::path baseDirectory = std::filesystem::current_path();
    system.setBaseDirectory(baseDirectory);
    system.setRecursive(true);
    
    while (true) {
        printMenu();
        
        int choice;
        std::cin >> choice;
        
        if (choice == 0) {
            std::cout << "\n感谢使用 OmniRename，再见！" << std::endl;
            break;
        }
        
        switch (choice) {
            case 1: {
                std::cout << "\n输入扫描目录路径 (留空使用当前目录): ";
                std::cin.ignore();
                std::string path;
                std::getline(std::cin, path);
                
                if (!path.empty()) {
                    if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
                        baseDirectory = path;
                        system.setBaseDirectory(baseDirectory);
                        isScanned = false;
                        std::cout << "扫描目录已设置为: " << baseDirectory << std::endl;
                    } else {
                        std::cout << "错误: 无效的目录路径!" << std::endl;
                    }
                }
                break;
            }
            case 2: {
                addFileFilters(system);
                isScanned = false; // 需要重新扫描
                break;
            }
            case 3: {
                addRenameRules(system);
                break;
            }
            case 4: {
                std::cout << "\n选择冲突解决策略: " << std::endl;
                std::cout << "1. 自动重命名 (推荐)" << std::endl;
                std::cout << "2. 跳过冲突文件" << std::endl;
                std::cout << "3. 覆盖现有文件" << std::endl;
                std::cout << "4. 遇到冲突时中止" << std::endl;
                std::cout << "请输入选择 [1-4]: ";
                
                int strategyChoice;
                std::cin >> strategyChoice;
                
                ConflictStrategy strategy;
                switch (strategyChoice) {
                    case 1: strategy = ConflictStrategy::AUTO_RENAME; break;
                    case 2: strategy = ConflictStrategy::SKIP; break;
                    case 3: strategy = ConflictStrategy::OVERWRITE; break;
                    case 4: strategy = ConflictStrategy::ABORT; break;
                    default: strategy = ConflictStrategy::AUTO_RENAME; break;
                }
                
                system.setConflictStrategy(strategy);
                std::cout << "冲突解决策略已更新。" << std::endl;
                break;
            }
            case 5: {
                std::cout << "\n正在扫描目录: " << baseDirectory << "..." << std::endl;
                if (system.scanFiles()) {
                    isScanned = true;
                    std::cout << "扫描完成!" << std::endl;
                } else {
                    std::cout << "未找到匹配的文件或扫描失败。" << std::endl;
                }
                break;
            }
            case 6: {
                if (!isScanned) {
                    std::cout << "请先执行文件扫描操作。" << std::endl;
                    break;
                }
                
                std::cout << "\n正在生成预览..." << std::endl;
                std::vector<RenameOperation> operations = system.previewRename();
                printRenameOperations(operations);
                break;
            }
            case 7: {
                if (!isScanned) {
                    std::cout << "请先执行文件扫描操作。" << std::endl;
                    break;
                }
                
                std::cout << "\n执行预览以确认操作..." << std::endl;
                std::vector<RenameOperation> operations = system.previewRename();
                printRenameOperations(operations);
                
                std::cout << "\n是否确认执行重命名操作? (y/n): ";
                char confirm;
                std::cin >> confirm;
                
                if (confirm == 'y' || confirm == 'Y') {
                    std::cout << "\n正在执行重命名操作..." << std::endl;
                    if (system.executeRename()) {
                        std::cout << "重命名操作已成功完成!" << std::endl;
                    } else {
                        std::cout << "重命名操作失败或没有成功重命名的文件。" << std::endl;
                    }
                } else {
                    std::cout << "操作已取消。" << std::endl;
                }
                break;
            }
            case 8: {
                std::cout << "\n是否确认撤销最后一次重命名操作? (y/n): ";
                char confirm;
                std::cin >> confirm;
                
                if (confirm == 'y' || confirm == 'Y') {
                    if (system.undoRename()) {
                        std::cout << "撤销操作已成功完成!" << std::endl;
                    } else {
                        std::cout << "没有可撤销的操作或撤销失败。" << std::endl;
                    }
                }
                break;
            }
            case 9: {
                std::cout << "\n输入日志文件保存路径 (默认: rename_log.txt): ";
                std::cin.ignore();
                std::string logPath;
                std::getline(std::cin, logPath);
                
                if (logPath.empty()) {
                    logPath = "rename_log.txt";
                }
                
                if (system.exportLog(logPath)) {
                    std::cout << "日志已导出到: " << logPath << std::endl;
                } else {
                    std::cout << "日志导出失败。" << std::endl;
                }
                break;
            }
            case 10: {
                std::cout << "\n输入撤销脚本保存路径 (默认: undo_rename.bat): ";
                std::cin.ignore();
                std::string scriptPath;
                std::getline(std::cin, scriptPath);
                
                if (scriptPath.empty()) {
                    scriptPath = "undo_rename.bat";
                }
                
                if (system.exportUndoScript(scriptPath)) {
                    std::cout << "撤销脚本已导出到: " << scriptPath << std::endl;
                    std::cout << "注意: 请在执行脚本前关闭可能正在使用这些文件的应用程序。" << std::endl;
                } else {
                    std::cout << "撤销脚本导出失败。" << std::endl;
                }
                break;
            }
            default:
                std::cout << "无效的选择，请重新输入。" << std::endl;
                break;
        }
    }
    
    return 0;
}
