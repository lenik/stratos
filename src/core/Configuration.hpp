#ifndef STRATOS_CORE_CONFIGURATION_HPP
#define STRATOS_CORE_CONFIGURATION_HPP

#include <nlohmann/json.hpp>

#include <map>
#include <mutex>
#include <optional>
#include <string>

namespace stratos::core {

/**
 * @brief Configuration manager for Stratos
 * 
 * Handles loading, parsing, and accessing configuration from INI and JSON files
 */
class Configuration {
public:
    /**
     * @brief Construct a new Configuration object
     * @param configPath Path to configuration file
     */
    explicit Configuration(const std::string& configPath = "/opt/strato/etc/stratos.conf");
    
    /**
     * @brief Load configuration from file
     * @return true if successful, false otherwise
     */
    bool load();
    
    /**
     * @brief Save configuration to file
     * @return true if successful, false otherwise
     */
    bool save() const;
    
    /**
     * @brief Get a string value
     * @param section Configuration section
     * @param key Configuration key
     * @param defaultValue Default value if key not found
     * @return Configuration value
     */
    std::string getString(const std::string& section, 
                         const std::string& key,
                         const std::string& defaultValue = "") const;
    
    /**
     * @brief Get an integer value
     * @param section Configuration section
     * @param key Configuration key
     * @param defaultValue Default value if key not found
     * @return Configuration value
     */
    int getInt(const std::string& section,
              const std::string& key,
              int defaultValue = 0) const;
    
    /**
     * @brief Get a boolean value
     * @param section Configuration section
     * @param key Configuration key
     * @param defaultValue Default value if key not found
     * @return Configuration value
     */
    bool getBool(const std::string& section,
                const std::string& key,
                bool defaultValue = false) const;
    
    /**
     * @brief Get a double value
     * @param section Configuration section
     * @param key Configuration key
     * @param defaultValue Default value if key not found
     * @return Configuration value
     */
    double getDouble(const std::string& section,
                    const std::string& key,
                    double defaultValue = 0.0) const;
    
    /**
     * @brief Set a string value
     * @param section Configuration section
     * @param key Configuration key
     * @param value Value to set
     */
    void setString(const std::string& section,
                  const std::string& key,
                  const std::string& value);
    
    /**
     * @brief Set an integer value
     * @param section Configuration section
     * @param key Configuration key
     * @param value Value to set
     */
    void setInt(const std::string& section,
               const std::string& key,
               int value);
    
    /**
     * @brief Set a boolean value
     * @param section Configuration section
     * @param key Configuration key
     * @param value Value to set
     */
    void setBool(const std::string& section,
                const std::string& key,
                bool value);
    
    /**
     * @brief Check if a key exists
     * @param section Configuration section
     * @param key Configuration key
     * @return true if key exists
     */
    bool hasKey(const std::string& section, const std::string& key) const;
    
    /**
     * @brief Get all sections
     * @return Vector of section names
     */
    std::vector<std::string> getSections() const;
    
    /**
     * @brief Get all keys in a section
     * @param section Configuration section
     * @return Vector of key names
     */
    std::vector<std::string> getKeys(const std::string& section) const;
    
    /**
     * @brief Validate configuration
     * @return true if configuration is valid
     */
    bool validate() const;
    
    /**
     * @brief Get configuration as JSON
     * @return JSON representation
     */
    nlohmann::json toJson() const;
    
    /**
     * @brief Get the singleton instance
     * @return Configuration instance
     */
    static Configuration& getInstance();
    
private:
    std::string configPath;
    mutable std::mutex mutex;
    
    // Configuration data: section -> key -> value
    std::map<std::string, std::map<std::string, std::string>> data;
    
    /**
     * @brief Parse INI file content
     * @param content File content
     */
    void parseINI(const std::string& content);
    
    /**
     * @brief Parse JSON file content
     * @param content File content
     */
    void parseJSON(const std::string& content);
    
    /**
     * @brief Trim whitespace from string
     * @param str String to trim
     * @return Trimmed string
     */
    static std::string trim(const std::string& str);
};

// Convenience macros
#define CONFIG_GET_STRING(section, key, default) \
    stratos::core::Configuration::getInstance().getString(section, key, default)

#define CONFIG_GET_INT(section, key, default) \
    stratos::core::Configuration::getInstance().getInt(section, key, default)

#define CONFIG_GET_BOOL(section, key, default) \
    stratos::core::Configuration::getInstance().getBool(section, key, default)

} // namespace stratos::core

#endif // STRATOS_CORE_CONFIGURATION_HPP
