#ifndef RENAMERULES_H
#define RENAMERULES_H

#include <string>
#include <regex>
#include <filesystem>
#include <unordered_set>
#include "OmniRename.h"

namespace OmniRename {

// 文本插入规则
class InsertTextRule : public RenameRule {
public:
    enum class InsertPosition {
        BEGINNING,
        END,
        BEFORE_EXTENSION,
        AFTER_EXTENSION
    };

    InsertTextRule(const std::string& text, InsertPosition position = InsertPosition::BEGINNING, int index = 0);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    std::string m_text;
    InsertPosition m_position;
    int m_index;
};

// 文本删除规则
class DeleteTextRule : public RenameRule {
public:
    DeleteTextRule(int startIndex, int endIndex = -1);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    int m_startIndex;
    int m_endIndex;
};

// 字符替换规则
class ReplaceTextRule : public RenameRule {
public:
    enum class ReplaceType {
        ALL,
        FIRST,
        LAST
    };

    ReplaceTextRule(const std::string& searchText, const std::string& replaceText,
                   ReplaceType replaceType = ReplaceType::ALL, bool caseSensitive = true);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    std::string m_searchText;
    std::string m_replaceText;
    ReplaceType m_replaceType;
    bool m_caseSensitive;
};

// 字符清除规则
class RemoveCharsRule : public RenameRule {
public:
    RemoveCharsRule(const std::string& charsToRemove, bool caseSensitive = true);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    std::unordered_set<char> m_charsToRemove;
    bool m_caseSensitive;
};

// 文本修剪规则
class TrimTextRule : public RenameRule {
public:
    enum class TrimType {
        BOTH,
        LEADING,
        TRAILING,
        ALL_WHITESPACE
    };

    TrimTextRule(TrimType trimType = TrimType::BOTH);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    TrimType m_trimType;
};

// 正则表达式替换规则
class RegexReplaceRule : public RenameRule {
public:
    RegexReplaceRule(const std::string& regexPattern, const std::string& replacePattern, bool caseSensitive = true);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    std::regex m_regex;
    std::string m_replacePattern;
};

// 大小写转换规则
enum class CaseTransformation {
    UPPERCASE,
    LOWERCASE,
    TITLE_CASE,
    SENTENCE_CASE,
    INVERT_CASE
};

class CaseTransformRule : public RenameRule {
public:
    CaseTransformRule(CaseTransformation transformation);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    CaseTransformation m_transformation;
    
    // 辅助方法
    std::string toTitleCase(const std::string& text);
    std::string toSentenceCase(const std::string& text);
    std::string invertCase(const std::string& text);
};

// 计数器规则
class CounterRule : public RenameRule {
public:
    CounterRule(int start = 1, int step = 1, int padding = 0, const std::string& prefix = "", const std::string& suffix = "");
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;
    
    // 重置计数器
    void resetCounter();

private:
    int m_start;
    int m_step;
    int m_padding;
    std::string m_prefix;
    std::string m_suffix;
    mutable int m_currentCounter;
};

// 随机字符串规则
class RandomStringRule : public RenameRule {
public:
    enum class CharacterSet {
        ALPHA,
        ALPHA_NUMERIC,
        NUMERIC,
        HEX,
        SPECIAL
    };

    RandomStringRule(size_t length, CharacterSet charSet = CharacterSet::ALPHA_NUMERIC);
    RandomStringRule(size_t length, const std::string& customCharSet);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    size_t m_length;
    std::string m_charSet;
    std::random_device m_randomDevice;
    std::mt19937 m_randomEngine;
};

// UUID生成规则
class UUIDRule : public RenameRule {
public:
    enum class UUIDVersion {
        V4,
        V5
    };

    UUIDRule(UUIDVersion version = UUIDVersion::V4, bool includeHyphens = true);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    UUIDVersion m_version;
    bool m_includeHyphens;
    
    // 生成UUID v4
    std::string generateUUIDv4() const;
    
    // 生成UUID v5 (基于文件信息)
    std::string generateUUIDv5(const FileInfo& fileInfo) const;
};

// 时间戳规则
class TimestampRule : public RenameRule {
public:
    enum class TimestampSource {
        CREATION,
        LAST_WRITE,
        LAST_ACCESS
    };

    TimestampRule(TimestampSource source = TimestampSource::LAST_WRITE, 
                 const std::string& format = "%Y%m%d_%H%M%S",
                 const std::string& prefix = "",
                 const std::string& suffix = "");
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    TimestampSource m_source;
    std::string m_format;
    std::string m_prefix;
    std::string m_suffix;
};

// 文件元数据规则
class MetadataRule : public RenameRule {
public:
    enum class MetadataType {
        FILENAME,
        EXTENSION,
        DIRECTORY,
        FILE_SIZE,
        FILE_SIZE_HUMAN
    };

    MetadataRule(MetadataType type, const std::string& prefix = "", const std::string& suffix = "");
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    MetadataType m_type;
    std::string m_prefix;
    std::string m_suffix;
    
    // 格式化文件大小
    std::string formatFileSize(std::uintmax_t size) const;
};

// 路径重构规则
class PathReconstructionRule : public RenameRule {
public:
    PathReconstructionRule(const std::string& pathPattern, bool createDirectories = true);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;
    
    // 检查是否需要创建目录
    bool shouldCreateDirectories() const;

private:
    std::string m_pathPattern;
    bool m_createDirectories;
};

// 组合规则
class CompositeRule : public RenameRule {
public:
    CompositeRule();
    void addRule(std::shared_ptr<RenameRule> rule);
    void removeRule(std::shared_ptr<RenameRule> rule);
    std::string apply(const FileInfo& fileInfo, int counter) override;
    std::string getName() const override;

private:
    std::vector<std::shared_ptr<RenameRule>> m_rules;
};

} // namespace OmniRename

#endif // RENAMERULES_H
