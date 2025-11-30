#include "StringEditor.h"
#include <cctype>
#include <algorithm>

std::string StringEditor::insert(const std::string& str, const std::string& text, size_t position) {
    if (position > str.size()) {
        position = str.size();
    }
    
    std::string result = str;
    result.insert(position, text);
    return result;
}

std::string StringEditor::insertPrefix(const std::string& str, const std::string& prefix) {
    return prefix + str;
}

std::string StringEditor::insertSuffix(const std::string& str, const std::string& suffix) {
    return str + suffix;
}

std::string StringEditor::erase(const std::string& str, size_t start, size_t length) {
    if (start >= str.size()) {
        return str;
    }
    
    size_t end = start + length;
    if (end > str.size()) {
        end = str.size();
    }
    
    std::string result = str;
    result.erase(start, end - start);
    return result;
}

std::string StringEditor::removeCharacters(const std::string& str, const std::string& chars_to_remove) {
    std::string result;
    result.reserve(str.size());
    
    for (char c : str) {
        if (chars_to_remove.find(c) == std::string::npos) {
            result += c;
        }
    }
    
    return result;
}

std::string StringEditor::replaceAll(const std::string& str, const std::string& from, const std::string& to) {
    if (from.empty()) {
        return str;
    }
    
    std::string result = str;
    size_t pos = 0;
    
    while ((pos = result.find(from, pos)) != std::string::npos) {
        result.replace(pos, from.size(), to);
        pos += to.size();
    }
    
    return result;
}

std::string StringEditor::replaceFirst(const std::string& str, const std::string& from, const std::string& to) {
    if (from.empty()) {
        return str;
    }
    
    std::string result = str;
    size_t pos = result.find(from);
    
    if (pos != std::string::npos) {
        result.replace(pos, from.size(), to);
    }
    
    return result;
}

std::string StringEditor::replaceRegex(const std::string& str, const std::regex& regex, const std::string& replacement) {
    return std::regex_replace(str, regex, replacement);
}

std::string StringEditor::trim(const std::string& str) {
    if (str.empty()) {
        return str;
    }
    
    size_t start = 0;
    while (start < str.size() && std::isspace(static_cast<unsigned char>(str[start]))) {
        start++;
    }
    
    if (start == str.size()) {
        return "";
    }
    
    size_t end = str.size() - 1;
    while (end > start && std::isspace(static_cast<unsigned char>(str[end]))) {
        end--;
    }
    
    return str.substr(start, end - start + 1);
}

std::string StringEditor::toUpperCase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), 
        [](unsigned char c) { return std::toupper(c); });
    return result;
}

std::string StringEditor::toLowerCase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), 
        [](unsigned char c) { return std::tolower(c); });
    return result;
}

std::string StringEditor::toTitleCase(const std::string& str) {
    std::string result = str;
    bool new_word = true;
    
    for (char& c : result) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            new_word = true;
        } else if (new_word) {
            c = std::toupper(static_cast<unsigned char>(c));
            new_word = false;
        } else {
            c = std::tolower(static_cast<unsigned char>(c));
        }
    }
    
    return result;
}

std::string StringEditor::swapCase(const std::string& str) {
    std::string result = str;
    
    for (char& c : result) {
        if (std::isupper(static_cast<unsigned char>(c))) {
            c = std::tolower(static_cast<unsigned char>(c));
        } else if (std::islower(static_cast<unsigned char>(c))) {
            c = std::toupper(static_cast<unsigned char>(c));
        }
    }
    
    return result;
}
