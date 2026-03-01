#include "stratos/core/Configuration.hpp"
#include "stratos/core/Logger.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace stratos::core {

Configuration::Configuration(const std::string& configPath)
    : configPath(configPath) {
}

bool Configuration::load() {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::ifstream file(configPath);
    if (!file.is_open()) {
        // Try to create default config
        return save();
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    file.close();
    
    // Detect format and parse
    if (content.find('{') != std::string::npos) {
        parseJSON(content);
    } else {
        parseINI(content);
    }
    
    return true;
}

bool Configuration::save() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::ofstream file(configPath);
    if (!file.is_open()) {
        return false;
    }
    
    // Write as INI format
    for (const auto& [section, keys] : data) {
        file << "[" << section << "]\n";
        for (const auto& [key, value] : keys) {
            file << key << " = " << value << "\n";
        }
        file << "\n";
    }
    
    file.close();
    return true;
}

std::string Configuration::getString(const std::string& section,
                                    const std::string& key,
                                    const std::string& defaultValue) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto sectionIt = data.find(section);
    if (sectionIt == data.end()) {
        return defaultValue;
    }
    
    auto keyIt = sectionIt->second.find(key);
    if (keyIt == sectionIt->second.end()) {
        return defaultValue;
    }
    
    return keyIt->second;
}

int Configuration::getInt(const std::string& section,
                         const std::string& key,
                         int defaultValue) const {
    std::string value = getString(section, key, "");
    if (value.empty()) {
        return defaultValue;
    }
    
    try {
        return std::stoi(value);
    } catch (...) {
        return defaultValue;
    }
}

bool Configuration::getBool(const std::string& section,
                           const std::string& key,
                           bool defaultValue) const {
    std::string value = getString(section, key, "");
    if (value.empty()) {
        return defaultValue;
    }
    
    // Convert to lowercase
    std::transform(value.begin(), value.end(), value.begin(),
                  [](unsigned char c) { return std::tolower(c); });
    
    return (value == "true" || value == "yes" || value == "1" || value == "on");
}

double Configuration::getDouble(const std::string& section,
                               const std::string& key,
                               double defaultValue) const {
    std::string value = getString(section, key, "");
    if (value.empty()) {
        return defaultValue;
    }
    
    try {
        return std::stod(value);
    } catch (...) {
        return defaultValue;
    }
}

void Configuration::setString(const std::string& section,
                             const std::string& key,
                             const std::string& value) {
    std::lock_guard<std::mutex> lock(mutex);
    data[section][key] = value;
}

void Configuration::setInt(const std::string& section,
                          const std::string& key,
                          int value) {
    setString(section, key, std::to_string(value));
}

void Configuration::setBool(const std::string& section,
                           const std::string& key,
                           bool value) {
    setString(section, key, value ? "true" : "false");
}

bool Configuration::hasKey(const std::string& section, const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto sectionIt = data.find(section);
    if (sectionIt == data.end()) {
        return false;
    }
    
    return sectionIt->second.find(key) != sectionIt->second.end();
}

std::vector<std::string> Configuration::getSections() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<std::string> sections;
    for (const auto& [section, _] : data) {
        sections.push_back(section);
    }
    return sections;
}

std::vector<std::string> Configuration::getKeys(const std::string& section) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto sectionIt = data.find(section);
    if (sectionIt == data.end()) {
        return {};
    }
    
    std::vector<std::string> keys;
    for (const auto& [key, _] : sectionIt->second) {
        keys.push_back(key);
    }
    return keys;
}

bool Configuration::validate() const {
    // Check required sections
    if (!hasKey("core", "listen_port")) {
        return false;
    }
    
    if (!hasKey("core", "admin_email")) {
        return false;
    }
    
    // Check port range
    int port = getInt("core", "listen_port", 0);
    if (port < 1 || port > 65535) {
        return false;
    }
    
    return true;
}

nlohmann::json Configuration::toJson() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    nlohmann::json json;
    for (const auto& [section, keys] : data) {
        for (const auto& [key, value] : keys) {
            json[section][key] = value;
        }
    }
    return json;
}

Configuration& Configuration::getInstance() {
    static Configuration instance;
    return instance;
}

void Configuration::parseINI(const std::string& content) {
    std::istringstream stream(content);
    std::string line;
    std::string currentSection;
    
    while (std::getline(stream, line)) {
        line = trim(line);
        
        // Skip empty lines and comments
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }
        
        // Section header
        if (line[0] == '[' && line.back() == ']') {
            currentSection = trim(line.substr(1, line.size() - 2));
            continue;
        }
        
        // Key-value pair
        size_t eqPos = line.find('=');
        if (eqPos != std::string::npos && !currentSection.empty()) {
            std::string key = trim(line.substr(0, eqPos));
            std::string value = trim(line.substr(eqPos + 1));
            data[currentSection][key] = value;
        }
    }
}

void Configuration::parseJSON(const std::string& content) {
    try {
        nlohmann::json json = nlohmann::json::parse(content);
        
        for (const auto& [section, keys] : json.items()) {
            if (keys.is_object()) {
                for (const auto& [key, value] : keys.items()) {
                    if (value.is_string()) {
                        data[section][key] = value.get<std::string>();
                    } else {
                        data[section][key] = value.dump();
                    }
                }
            }
        }
    } catch (const std::exception& e) {
        // Log error but don't fail
        Logger::getInstance().error("Configuration", 
                                   std::string("Failed to parse JSON: ") + e.what());
    }
}

std::string Configuration::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

} // namespace stratos::core
