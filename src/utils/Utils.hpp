#ifndef STRATOS_UTILS_UTILS_HPP
#define STRATOS_UTILS_UTILS_HPP

#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include <sys/stat.h>

namespace stratos::utils {

std::string trim(const std::string& str);
std::string toLower(const std::string& str);
std::string toUpper(const std::string& str);
std::vector<std::string> split(const std::string& str, char delimiter);
std::string join(const std::vector<std::string>& parts, const std::string& delimiter);
std::string getCurrentTimestamp();
std::string generateId(int length = 8);
bool fileExists(const std::string& path);
std::string readFile(const std::string& path);
bool writeFile(const std::string& path, const std::string& content);

} // namespace stratos::utils

#endif // STRATOS_UTILS_UTILS_HPP
