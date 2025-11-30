#include "FileScanner.h"
#include <chrono>
#include <algorithm>
#include <iostream>

namespace OmniRename {

FileScanner::FileScanner()
    : m_recursive(true)
    , m_maxDepth(-1)
    , m_totalFilesScanned(0)
{
}

FileScanner::~FileScanner()
{
}

void FileScanner::setBaseDirectory(const std::filesystem::path& directory)
{
    m_baseDirectory = directory;
}

void FileScanner::setRecursive(bool recursive)
{
    m_recursive = recursive;
}

void FileScanner::setMaxDepth(int depth)
{
    m_maxDepth = depth;
}

void FileScanner::addFilter(std::shared_ptr<FileFilter> filter)
{
    m_filters.push_back(filter);
}

void FileScanner::removeAllFilters()
{
    m_filters.clear();
}

std::vector<FileInfo> FileScanner::scan()
{
    m_scannedFiles.clear();
    m_totalFilesScanned = 0;
    
    m_startTime = std::chrono::high_resolution_clock::now();
    
    try {
        if (std::filesystem::exists(m_baseDirectory) && std::filesystem::is_directory(m_baseDirectory)) {
            scanDirectory(m_baseDirectory, 0);
        }
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "扫描目录时出错: " << e.what() << std::endl;
    }
    
    m_endTime = std::chrono::high_resolution_clock::now();
    
    return m_scannedFiles;
}

size_t FileScanner::getTotalFilesScanned() const
{
    return m_totalFilesScanned;
}

size_t FileScanner::getTotalFilesMatched() const
{
    return m_scannedFiles.size();
}

double FileScanner::getScanTimeSeconds() const
{
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(m_endTime - m_startTime);
    return duration.count() / 1000.0;
}

void FileScanner::scanDirectory(const std::filesystem::path& directory, int currentDepth)
{
    // 检查深度限制
    if (m_maxDepth >= 0 && currentDepth > m_maxDepth) {
        return;
    }
    
    try {
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            try {
                if (std::filesystem::is_regular_file(entry)) {
                    m_totalFilesScanned++;
                    
                    // 收集文件信息
                    FileInfo fileInfo = collectFileInfo(entry);
                    
                    // 应用所有过滤器
                    bool includeFile = true;
                    for (const auto& filter : m_filters) {
                        if (!filter->shouldInclude(fileInfo)) {
                            includeFile = false;
                            break;
                        }
                    }
                    
                    if (includeFile) {
                        m_scannedFiles.push_back(fileInfo);
                    }
                } else if (std::filesystem::is_directory(entry) && m_recursive) {
                    // 递归扫描子目录
                    scanDirectory(entry, currentDepth + 1);
                }
            } catch (const std::filesystem::filesystem_error& e) {
                // 忽略无法访问的文件或目录
                continue;
            }
        }
    } catch (const std::filesystem::filesystem_error& e) {
        // 忽略无法访问的目录
    }
}

FileInfo FileScanner::collectFileInfo(const std::filesystem::directory_entry& entry)
{
    FileInfo info;
    info.originalPath = entry.path();
    info.newPath = entry.path(); // 初始化为原始路径
    info.size = std::filesystem::file_size(entry);
    
    // 获取文件时间戳（C++17标准不直接提供获取创建时间的方法，这里使用最后写入时间）
    auto ftime = std::filesystem::last_write_time(entry);
    auto system_time = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        ftime - decltype(ftime)::clock::now() + std::chrono::system_clock::now());
    info.creationTime = system_time;
    info.lastWriteTime = system_time;
    info.lastAccessTime = system_time;
    
    // 获取文件属性
    info.attributes = getFileAttributes(entry.path());
    
    return info;
}

FileAttribute FileScanner::getFileAttributes(const std::filesystem::path& path)
{
    FileAttribute attr = FileAttribute::NORMAL;
    
    // 在Windows上，可以使用GetFileAttributes API获取更多属性
    // 在Linux/Unix上，可以使用stat获取更多属性
    // 这里为简化版本，仅设置NORMAL属性
    
    return attr;
}

// ExtensionFilter 实现
ExtensionFilter::ExtensionFilter(const std::vector<std::string>& extensions, bool caseSensitive)
    : m_caseSensitive(caseSensitive)
{
    for (const auto& ext : extensions) {
        std::string extension = ext;
        // 确保扩展名前面有点号
        if (!extension.empty() && extension[0] != '.') {
            extension = "." + extension;
        }
        
        if (!m_caseSensitive) {
            // 转换为小写
            std::transform(extension.begin(), extension.end(), extension.begin(), 
                          [](unsigned char c){ return std::tolower(c); });
        }
        
        m_extensions.insert(extension);
    }
}

bool ExtensionFilter::shouldInclude(const FileInfo& fileInfo) const
{
    std::string extension = fileInfo.originalPath.extension().string();
    
    if (!m_caseSensitive) {
        std::transform(extension.begin(), extension.end(), extension.begin(),
                      [](unsigned char c){ return std::tolower(c); });
    }
    
    return m_extensions.find(extension) != m_extensions.end();
}

// SizeFilter 实现
SizeFilter::SizeFilter(std::uintmax_t minSize, std::uintmax_t maxSize)
    : m_minSize(minSize)
    , m_maxSize(maxSize)
{
}

bool SizeFilter::shouldInclude(const FileInfo& fileInfo) const
{
    return fileInfo.size >= m_minSize && fileInfo.size <= m_maxSize;
}

// AttributeFilter 实现
AttributeFilter::AttributeFilter(FileAttribute requiredAttributes, FileAttribute excludedAttributes)
    : m_requiredAttributes(requiredAttributes)
    , m_excludedAttributes(excludedAttributes)
{
}

bool AttributeFilter::shouldInclude(const FileInfo& fileInfo) const
{
    // 简化实现，实际应用中需要更复杂的位运算
    return fileInfo.attributes == m_requiredAttributes && fileInfo.attributes != m_excludedAttributes;
}

// FilenameFilter 实现
FilenameFilter::FilenameFilter(const std::string& pattern, MatchType matchType, bool caseSensitive)
    : m_pattern(pattern)
    , m_matchType(matchType)
    , m_caseSensitive(caseSensitive)
{
}

bool FilenameFilter::shouldInclude(const FileInfo& fileInfo) const
{
    std::string filename = fileInfo.originalPath.filename().string();
    std::string pattern = m_pattern;
    
    if (!m_caseSensitive) {
        std::transform(filename.begin(), filename.end(), filename.begin(),
                      [](unsigned char c){ return std::tolower(c); });
        std::transform(pattern.begin(), pattern.end(), pattern.begin(),
                      [](unsigned char c){ return std::tolower(c); });
    }
    
    switch (m_matchType) {
        case MatchType::CONTAINS:
            return filename.find(pattern) != std::string::npos;
        case MatchType::STARTS_WITH:
            return filename.size() >= pattern.size() && filename.compare(0, pattern.size(), pattern) == 0;
        case MatchType::ENDS_WITH:
            return filename.size() >= pattern.size() && filename.compare(filename.size() - pattern.size(), pattern.size(), pattern) == 0;
        case MatchType::EQUALS:
            return filename == pattern;
        default:
            return false;
    }
}

// RegexFilter 实现
RegexFilter::RegexFilter(const std::string& regexPattern, bool caseSensitive)
    : m_regex(regexPattern, caseSensitive ? std::regex::ECMAScript : std::regex::ECMAScript | std::regex::icase)
{
}

bool RegexFilter::shouldInclude(const FileInfo& fileInfo) const
{
    std::string filename = fileInfo.originalPath.filename().string();
    return std::regex_match(filename, m_regex);
}

// DateFilter 实现
DateFilter::DateFilter(DateType dateType, const std::chrono::system_clock::time_point& startDate, const std::chrono::system_clock::time_point& endDate)
    : m_dateType(dateType)
    , m_startDate(startDate)
    , m_endDate(endDate)
{
}

bool DateFilter::shouldInclude(const FileInfo& fileInfo) const
{
    std::chrono::system_clock::time_point dateToCheck;
    
    switch (m_dateType) {
        case DateType::CREATION:
            dateToCheck = fileInfo.creationTime;
            break;
        case DateType::LAST_WRITE:
            dateToCheck = fileInfo.lastWriteTime;
            break;
        case DateType::LAST_ACCESS:
            dateToCheck = fileInfo.lastAccessTime;
            break;
        default:
            return false;
    }
    
    return dateToCheck >= m_startDate && dateToCheck <= m_endDate;
}

} // namespace OmniRename
