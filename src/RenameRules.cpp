#include "RenameRules.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <random>
#include <cctype>
#include <functional>

namespace OmniRename {

// InsertTextRule 实现
InsertTextRule::InsertTextRule(const std::string& text, InsertPosition position, int index)
    : m_text(text)
    , m_position(position)
    , m_index(index)
{
}

std::string InsertTextRule::apply(const FileInfo& fileInfo, int counter)
{
    std::string filename = fileInfo.originalPath.stem().string();
    std::string extension = fileInfo.originalPath.extension().string();
    std::string result;
    
    switch (m_position) {
        case InsertPosition::BEGINNING:
            result = m_text + filename + extension;
            break;
        case InsertPosition::END:
            result = filename + m_text + extension;
            break;
        case InsertPosition::BEFORE_EXTENSION:
            result = filename + m_text + extension;
            break;
        case InsertPosition::AFTER_EXTENSION:
            // 这种情况比较特殊，可能需要特殊处理
            result = filename + extension + m_text;
            break;
        default:
            // 在指定索引位置插入
            if (m_index >= 0 && m_index <= static_cast<int>(filename.length())) {
                result = filename.substr(0, m_index) + m_text + filename.substr(m_index) + extension;
            } else {
                result = filename + extension;
            }
            break;
    }
    
    return result;
}

std::string InsertTextRule::getName() const
{
    return "文本插入规则";
}

// DeleteTextRule 实现
DeleteTextRule::DeleteTextRule(int startIndex, int endIndex)
    : m_startIndex(startIndex)
    , m_endIndex(endIndex)
{
}

std::string DeleteTextRule::apply(const FileInfo& fileInfo, int counter)
{
    std::string filename = fileInfo.originalPath.stem().string();
    std::string extension = fileInfo.originalPath.extension().string();
    
    // 调整索引以确保有效性
    int start = std::max(0, m_startIndex);
    int end = m_endIndex < 0 ? static_cast<int>(filename.length()) : m_endIndex;
    start = std::min(start, static_cast<int>(filename.length()));
    end = std::min(end, static_cast<int>(filename.length()));
    
    if (start >= end) {
        return filename + extension;
    }
    
    std::string result = filename.substr(0, start) + filename.substr(end) + extension;
    return result;
}

std::string DeleteTextRule::getName() const
{
    return "文本删除规则";
}

// ReplaceTextRule 实现
ReplaceTextRule::ReplaceTextRule(const std::string& searchText, const std::string& replaceText, ReplaceType replaceType, bool caseSensitive)
    : m_searchText(searchText)
    , m_replaceText(replaceText)
    , m_replaceType(replaceType)
    , m_caseSensitive(caseSensitive)
{
}

std::string ReplaceTextRule::apply(const FileInfo& fileInfo, int counter)
{
    std::string filename = fileInfo.originalPath.stem().string();
    std::string extension = fileInfo.originalPath.extension().string();
    std::string result = filename;
    
    if (m_caseSensitive) {
        switch (m_replaceType) {
            case ReplaceType::ALL:
                {
                    size_t pos = 0;
                    while ((pos = result.find(m_searchText, pos)) != std::string::npos) {
                        result.replace(pos, m_searchText.length(), m_replaceText);
                        pos += m_replaceText.length();
                    }
                }
                break;
            case ReplaceType::FIRST:
                {
                    size_t pos = result.find(m_searchText);
                    if (pos != std::string::npos) {
                        result.replace(pos, m_searchText.length(), m_replaceText);
                    }
                }
                break;
            case ReplaceType::LAST:
                {
                    size_t pos = result.rfind(m_searchText);
                    if (pos != std::string::npos) {
                        result.replace(pos, m_searchText.length(), m_replaceText);
                    }
                }
                break;
        }
    } else {
        // 不区分大小写的替换
        std::string lowerResult = result;
        std::string lowerSearch = m_searchText;
        std::transform(lowerResult.begin(), lowerResult.end(), lowerResult.begin(),
                      [](unsigned char c){ return std::tolower(c); });
        std::transform(lowerSearch.begin(), lowerSearch.end(), lowerSearch.begin(),
                      [](unsigned char c){ return std::tolower(c); });
        
        switch (m_replaceType) {
            case ReplaceType::ALL:
                {
                    size_t pos = 0;
                    while ((pos = lowerResult.find(lowerSearch, pos)) != std::string::npos) {
                        result.replace(pos, m_searchText.length(), m_replaceText);
                        lowerResult.replace(pos, m_searchText.length(), m_replaceText);
                        pos += m_replaceText.length();
                    }
                }
                break;
            case ReplaceType::FIRST:
                {
                    size_t pos = lowerResult.find(lowerSearch);
                    if (pos != std::string::npos) {
                        result.replace(pos, m_searchText.length(), m_replaceText);
                    }
                }
                break;
            case ReplaceType::LAST:
                {
                    size_t pos = lowerResult.rfind(lowerSearch);
                    if (pos != std::string::npos) {
                        result.replace(pos, m_searchText.length(), m_replaceText);
                    }
                }
                break;
        }
    }
    
    return result + extension;
}

std::string ReplaceTextRule::getName() const
{
    return "文本替换规则";
}

// RemoveCharsRule 实现
RemoveCharsRule::RemoveCharsRule(const std::string& charsToRemove, bool caseSensitive)
    : m_caseSensitive(caseSensitive)
{
    if (caseSensitive) {
        for (char c : charsToRemove) {
            m_charsToRemove.insert(c);
        }
    } else {
        for (char c : charsToRemove) {
            m_charsToRemove.insert(std::tolower(c));
            m_charsToRemove.insert(std::toupper(c));
        }
    }
}

std::string RemoveCharsRule::apply(const FileInfo& fileInfo, int counter)
{
    std::string filename = fileInfo.originalPath.stem().string();
    std::string extension = fileInfo.originalPath.extension().string();
    std::string result;
    
    for (char c : filename) {
        if (m_charsToRemove.find(c) == m_charsToRemove.end()) {
            result += c;
        }
    }
    
    return result + extension;
}

std::string RemoveCharsRule::getName() const
{
    return "字符清除规则";
}

// TrimTextRule 实现
TrimTextRule::TrimTextRule(TrimType trimType)
    : m_trimType(trimType)
{
}

std::string TrimTextRule::apply(const FileInfo& fileInfo, int counter)
{
    std::string filename = fileInfo.originalPath.stem().string();
    std::string extension = fileInfo.originalPath.extension().string();
    std::string result = filename;
    
    switch (m_trimType) {
        case TrimType::LEADING:
            {
                size_t start = result.find_first_not_of(" \t\r\n");
                if (start != std::string::npos) {
                    result = result.substr(start);
                } else {
                    result = "";
                }
            }
            break;
        case TrimType::TRAILING:
            {
                size_t end = result.find_last_not_of(" \t\r\n");
                if (end != std::string::npos) {
                    result = result.substr(0, end + 1);
                } else {
                    result = "";
                }
            }
            break;
        case TrimType::BOTH:
            {
                size_t start = result.find_first_not_of(" \t\r\n");
                size_t end = result.find_last_not_of(" \t\r\n");
                if (start != std::string::npos && end != std::string::npos) {
                    result = result.substr(start, end - start + 1);
                } else {
                    result = "";
                }
            }
            break;
        case TrimType::ALL_WHITESPACE:
            result.erase(std::remove_if(result.begin(), result.end(), 
                                      [](unsigned char c){ return std::isspace(c); }),
                        result.end());
            break;
    }
    
    return result + extension;
}

std::string TrimTextRule::getName() const
{
    return "文本修剪规则";
}

// RegexReplaceRule 实现
RegexReplaceRule::RegexReplaceRule(const std::string& regexPattern, const std::string& replacePattern, bool caseSensitive)
    : m_regex(regexPattern, caseSensitive ? std::regex::ECMAScript : std::regex::ECMAScript | std::regex::icase)
    , m_replacePattern(replacePattern)
{
}

std::string RegexReplaceRule::apply(const FileInfo& fileInfo, int counter)
{
    std::string filename = fileInfo.originalPath.stem().string();
    std::string extension = fileInfo.originalPath.extension().string();
    
    std::string result = std::regex_replace(filename, m_regex, m_replacePattern);
    
    return result + extension;
}

std::string RegexReplaceRule::getName() const
{
    return "正则表达式替换规则";
}

// CaseTransformRule 实现
CaseTransformRule::CaseTransformRule(CaseTransformation transformation)
    : m_transformation(transformation)
{
}

std::string CaseTransformRule::apply(const FileInfo& fileInfo, int counter)
{
    std::string filename = fileInfo.originalPath.stem().string();
    std::string extension = fileInfo.originalPath.extension().string();
    std::string result;
    
    switch (m_transformation) {
        case CaseTransformation::UPPERCASE:
            result = filename;
            std::transform(result.begin(), result.end(), result.begin(),
                          [](unsigned char c){ return std::toupper(c); });
            break;
        case CaseTransformation::LOWERCASE:
            result = filename;
            std::transform(result.begin(), result.end(), result.begin(),
                          [](unsigned char c){ return std::tolower(c); });
            break;
        case CaseTransformation::TITLE_CASE:
            result = toTitleCase(filename);
            break;
        case CaseTransformation::SENTENCE_CASE:
            result = toSentenceCase(filename);
            break;
        case CaseTransformation::INVERT_CASE:
            result = invertCase(filename);
            break;
        default:
            result = filename;
            break;
    }
    
    return result + extension;
}

std::string CaseTransformRule::getName() const
{
    return "大小写转换规则";
}

std::string CaseTransformRule::toTitleCase(const std::string& text)
{
    std::string result = text;
    bool nextToUpper = true;
    
    for (size_t i = 0; i < result.length(); ++i) {
        if (std::isspace(result[i]) || result[i] == '-' || result[i] == '_') {
            nextToUpper = true;
        } else if (nextToUpper) {
            result[i] = std::toupper(result[i]);
            nextToUpper = false;
        } else {
            result[i] = std::tolower(result[i]);
        }
    }
    
    return result;
}

std::string CaseTransformRule::toSentenceCase(const std::string& text)
{
    std::string result = text;
    bool nextToUpper = true;
    
    for (size_t i = 0; i < result.length(); ++i) {
        if (std::isspace(result[i])) {
            // 保持空格
        } else if (nextToUpper) {
            result[i] = std::toupper(result[i]);
            nextToUpper = false;
        } else {
            result[i] = std::tolower(result[i]);
        }
    }
    
    return result;
}

std::string CaseTransformRule::invertCase(const std::string& text)
{
    std::string result = text;
    
    for (char& c : result) {
        if (std::isupper(c)) {
            c = std::tolower(c);
        } else if (std::islower(c)) {
            c = std::toupper(c);
        }
    }
    
    return result;
}

// CounterRule 实现
CounterRule::CounterRule(int start, int step, int padding, const std::string& prefix, const std::string& suffix)
    : m_start(start)
    , m_step(step)
    , m_padding(padding)
    , m_prefix(prefix)
    , m_suffix(suffix)
    , m_currentCounter(start)
{
}

std::string CounterRule::apply(const FileInfo& fileInfo, int counter)
{
    std::ostringstream oss;
    oss << m_prefix;
    oss << std::setw(m_padding) << std::setfill('0') << m_currentCounter;
    oss << m_suffix;
    
    m_currentCounter += m_step;
    
    return oss.str();
}

std::string CounterRule::getName() const
{
    return "计数器规则";
}

void CounterRule::resetCounter()
{
    m_currentCounter = m_start;
}

// RandomStringRule 实现
RandomStringRule::RandomStringRule(size_t length, CharacterSet charSet)
    : m_length(length)
    , m_randomEngine(m_randomDevice())
{
    switch (charSet) {
        case CharacterSet::ALPHA:
            m_charSet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
            break;
        case CharacterSet::ALPHA_NUMERIC:
            m_charSet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
            break;
        case CharacterSet::NUMERIC:
            m_charSet = "0123456789";
            break;
        case CharacterSet::HEX:
            m_charSet = "0123456789ABCDEF";
            break;
        case CharacterSet::SPECIAL:
            m_charSet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*()";
            break;
    }
}

RandomStringRule::RandomStringRule(size_t length, const std::string& customCharSet)
    : m_length(length)
    , m_charSet(customCharSet)
    , m_randomEngine(m_randomDevice())
{
}

std::string RandomStringRule::apply(const FileInfo& fileInfo, int counter)
{
    if (m_charSet.empty()) {
        return "";
    }
    
    std::string result;
    result.reserve(m_length);
    
    std::uniform_int_distribution<> dist(0, static_cast<int>(m_charSet.size() - 1));
    
    for (size_t i = 0; i < m_length; ++i) {
        result += m_charSet[dist(m_randomEngine)];
    }
    
    return result;
}

std::string RandomStringRule::getName() const
{
    return "随机字符串规则";
}

// UUIDRule 实现
UUIDRule::UUIDRule(UUIDVersion version, bool includeHyphens)
    : m_version(version)
    , m_includeHyphens(includeHyphens)
{
}

std::string UUIDRule::apply(const FileInfo& fileInfo, int counter)
{
    std::string uuid;
    
    switch (m_version) {
        case UUIDVersion::V4:
            uuid = generateUUIDv4();
            break;
        case UUIDVersion::V5:
            uuid = generateUUIDv5(fileInfo);
            break;
    }
    
    if (!m_includeHyphens) {
        // 移除连字符
        uuid.erase(std::remove(uuid.begin(), uuid.end(), '-'), uuid.end());
    }
    
    return uuid;
}

std::string UUIDRule::getName() const
{
    return "UUID生成规则";
}

std::string UUIDRule::generateUUIDv4() const
{
    // 简化的UUID v4生成实现
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(0, 255);
    
    std::ostringstream oss;
    
    for (int i = 0; i < 16; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) {
            oss << '-';
        }
        
        uint8_t byte = static_cast<uint8_t>(dist(gen));
        
        // 设置版本和变体位
        if (i == 6) {
            byte = (byte & 0x0F) | 0x40; // 版本 4
        } else if (i == 8) {
            byte = (byte & 0x3F) | 0x80; // 变体 1
        }
        
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
    }
    
    return oss.str();
}

std::string UUIDRule::generateUUIDv5(const FileInfo& fileInfo) const
{
    // 简化的UUID v5生成（基于文件名和路径）
    // 实际应用中应使用标准的UUID v5算法（基于SHA-1）
    std::string input = fileInfo.originalPath.string();
    
    // 这里使用简单的哈希作为示例
    std::hash<std::string> hasher;
    uint64_t hash = hasher(input);
    
    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << hash;
    
    std::string result = oss.str();
    
    // 格式化为UUID样式并设置版本/变体位
    result.insert(8, "-");
    result.insert(13, "-");
    result.insert(18, "-");
    result.insert(23, "-");
    
    // 设置版本为5
    result[14] = '5';
    
    return result;
}

// TimestampRule 实现
TimestampRule::TimestampRule(TimestampSource source, const std::string& format, const std::string& prefix, const std::string& suffix)
    : m_source(source)
    , m_format(format)
    , m_prefix(prefix)
    , m_suffix(suffix)
{
}

std::string TimestampRule::apply(const FileInfo& fileInfo, int counter)
{
    std::chrono::system_clock::time_point timePoint;
    
    switch (m_source) {
        case TimestampSource::CREATION:
            timePoint = fileInfo.creationTime;
            break;
        case TimestampSource::LAST_WRITE:
            timePoint = fileInfo.lastWriteTime;
            break;
        case TimestampSource::LAST_ACCESS:
            timePoint = fileInfo.lastAccessTime;
            break;
    }
    
    // 转换为time_t
    std::time_t time = std::chrono::system_clock::to_time_t(timePoint);
    std::tm localTime;
    
#if defined(_WIN32)
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif
    
    std::ostringstream oss;
    oss << m_prefix;
    
    // 格式化时间
    char buffer[100];
    std::strftime(buffer, sizeof(buffer), m_format.c_str(), &localTime);
    oss << buffer;
    
    oss << m_suffix;
    
    return oss.str();
}

std::string TimestampRule::getName() const
{
    return "时间戳规则";
}

// MetadataRule 实现
MetadataRule::MetadataRule(MetadataType type, const std::string& prefix, const std::string& suffix)
    : m_type(type)
    , m_prefix(prefix)
    , m_suffix(suffix)
{
}

std::string MetadataRule::apply(const FileInfo& fileInfo, int counter)
{
    std::ostringstream oss;
    oss << m_prefix;
    
    switch (m_type) {
        case MetadataType::FILENAME:
            oss << fileInfo.originalPath.stem().string();
            break;
        case MetadataType::EXTENSION:
            oss << fileInfo.originalPath.extension().string().substr(1); // 去掉点号
            break;
        case MetadataType::DIRECTORY:
            oss << fileInfo.originalPath.parent_path().filename().string();
            break;
        case MetadataType::FILE_SIZE:
            oss << fileInfo.size;
            break;
        case MetadataType::FILE_SIZE_HUMAN:
            oss << formatFileSize(fileInfo.size);
            break;
    }
    
    oss << m_suffix;
    
    return oss.str();
}

std::string MetadataRule::getName() const
{
    return "元数据规则";
}

std::string MetadataRule::formatFileSize(std::uintmax_t size) const
{
    const char* units[] = { "B", "KB", "MB", "GB", "TB" };
    int unitIndex = 0;
    double sizeDouble = static_cast<double>(size);
    
    while (sizeDouble >= 1024.0 && unitIndex < 4) {
        sizeDouble /= 1024.0;
        unitIndex++;
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << sizeDouble << " " << units[unitIndex];
    
    return oss.str();
}

// PathReconstructionRule 实现
PathReconstructionRule::PathReconstructionRule(const std::string& pathPattern, bool createDirectories)
    : m_pathPattern(pathPattern)
    , m_createDirectories(createDirectories)
{
}

std::string PathReconstructionRule::apply(const FileInfo& fileInfo, int counter)
{
    // 简化实现，实际应用中应支持更复杂的路径模式
    // 这里直接返回模式作为相对路径的一部分
    std::string filename = fileInfo.originalPath.filename().string();
    
    if (m_pathPattern.empty()) {
        return filename;
    }
    
    std::filesystem::path reconstructedPath(m_pathPattern);
    reconstructedPath /= filename;
    
    return reconstructedPath.string();
}

std::string PathReconstructionRule::getName() const
{
    return "路径重构规则";
}

bool PathReconstructionRule::shouldCreateDirectories() const
{
    return m_createDirectories;
}

// CompositeRule 实现
CompositeRule::CompositeRule()
{
}

void CompositeRule::addRule(std::shared_ptr<RenameRule> rule)
{
    m_rules.push_back(rule);
}

void CompositeRule::removeRule(std::shared_ptr<RenameRule> rule)
{
    auto it = std::find(m_rules.begin(), m_rules.end(), rule);
    if (it != m_rules.end()) {
        m_rules.erase(it);
    }
}

std::string CompositeRule::apply(const FileInfo& fileInfo, int counter)
{
    // 对于组合规则，我们需要特殊处理，因为规则可能需要应用到不同的部分
    // 这里简化实现，实际应用中可能需要更复杂的逻辑
    std::string filename = fileInfo.originalPath.stem().string();
    std::string extension = fileInfo.originalPath.extension().string();
    
    // 应用所有规则到文件名部分
    std::string processedFilename = filename;
    
    for (const auto& rule : m_rules) {
        FileInfo tempFileInfo = fileInfo;
        tempFileInfo.originalPath = processedFilename + extension;
        
        std::string result = rule->apply(tempFileInfo, counter);
        
        // 提取处理后的文件名部分（不含扩展名）
        size_t extPos = result.find_last_of('.');
        if (extPos != std::string::npos) {
            processedFilename = result.substr(0, extPos);
            extension = result.substr(extPos);
        } else {
            processedFilename = result;
            extension = fileInfo.originalPath.extension().string();
        }
    }
    
    return processedFilename + extension;
}

std::string CompositeRule::getName() const
{
    return "组合规则";
}

} // namespace OmniRename
