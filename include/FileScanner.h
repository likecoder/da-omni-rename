#ifndef FILESCANNER_H
#define FILESCANNER_H

#include "OmniRename.h"
#include <unordered_set>

namespace OmniRename {

// 文件扫描器类
class FileScanner {
public:
    FileScanner();
    ~FileScanner();

    // 设置基本参数
    void setBaseDirectory(const std::filesystem::path& directory);
    void setRecursive(bool recursive);
    void setMaxDepth(int depth);

    // 添加/移除过滤器
    void addFilter(std::shared_ptr<FileFilter> filter);
    void removeAllFilters();

    // 执行扫描
    std::vector<FileInfo> scan();

    // 获取扫描统计信息
    size_t getTotalFilesScanned() const;
    size_t getTotalFilesMatched() const;
    double getScanTimeSeconds() const;

private:
    // 递归扫描目录
    void scanDirectory(const std::filesystem::path& directory, int currentDepth);
    
    // 收集文件信息
    FileInfo collectFileInfo(const std::filesystem::directory_entry& entry);
    
    // 检查文件属性
    FileAttribute getFileAttributes(const std::filesystem::path& path);

    std::filesystem::path m_baseDirectory;
    bool m_recursive;
    int m_maxDepth;
    std::vector<std::shared_ptr<FileFilter>> m_filters;
    std::vector<FileInfo> m_scannedFiles;
    size_t m_totalFilesScanned;
    std::chrono::high_resolution_clock::time_point m_startTime;
    std::chrono::high_resolution_clock::time_point m_endTime;
};

// 扩展名过滤器
class ExtensionFilter : public FileFilter {
public:
    ExtensionFilter(const std::vector<std::string>& extensions, bool caseSensitive = false);
    bool shouldInclude(const FileInfo& fileInfo) const override;

private:
    std::unordered_set<std::string> m_extensions;
    bool m_caseSensitive;
};

// 文件大小过滤器
class SizeFilter : public FileFilter {
public:
    SizeFilter(std::uintmax_t minSize = 0, std::uintmax_t maxSize = -1);
    bool shouldInclude(const FileInfo& fileInfo) const override;

private:
    std::uintmax_t m_minSize;
    std::uintmax_t m_maxSize;
};

// 文件属性过滤器
class AttributeFilter : public FileFilter {
public:
    AttributeFilter(FileAttribute requiredAttributes, FileAttribute excludedAttributes = FileAttribute::NORMAL);
    bool shouldInclude(const FileInfo& fileInfo) const override;

private:
    FileAttribute m_requiredAttributes;
    FileAttribute m_excludedAttributes;
};

// 文件名过滤器（基于字符串匹配）
class FilenameFilter : public FileFilter {
public:
    enum class MatchType {
        CONTAINS,
        STARTS_WITH,
        ENDS_WITH,
        EQUALS
    };

    FilenameFilter(const std::string& pattern, MatchType matchType = MatchType::CONTAINS, bool caseSensitive = false);
    bool shouldInclude(const FileInfo& fileInfo) const override;

private:
    std::string m_pattern;
    MatchType m_matchType;
    bool m_caseSensitive;
};

// 正则表达式过滤器
class RegexFilter : public FileFilter {
public:
    RegexFilter(const std::string& regexPattern, bool caseSensitive = true);
    bool shouldInclude(const FileInfo& fileInfo) const override;

private:
    std::regex m_regex;
};

// 日期过滤器
class DateFilter : public FileFilter {
public:
    enum class DateType {
        CREATION,
        LAST_WRITE,
        LAST_ACCESS
    };

    DateFilter(DateType dateType, 
               const std::chrono::system_clock::time_point& startDate = std::chrono::system_clock::time_point::min(),
               const std::chrono::system_clock::time_point& endDate = std::chrono::system_clock::time_point::max());
    bool shouldInclude(const FileInfo& fileInfo) const override;

private:
    DateType m_dateType;
    std::chrono::system_clock::time_point m_startDate;
    std::chrono::system_clock::time_point m_endDate;
};

} // namespace OmniRename

#endif // FILESCANNER_H
