#ifndef STRATOS_SECURITY_AUTHMANAGER_HPP
#define STRATOS_SECURITY_AUTHMANAGER_HPP

#include <string>

namespace stratos::security {

class AuthManager {
public:
    static AuthManager& getInstance();
    
    bool initialize();
    void shutdown();
    
    std::string hashPassword(const std::string& password);
    bool verifyPassword(const std::string& password, const std::string& hash);
    std::string generateToken();
    bool validateToken(const std::string& token);
    
private:
    AuthManager() = default;
    ~AuthManager() = default;
    
    AuthManager(const AuthManager&) = delete;
    AuthManager& operator=(const AuthManager&) = delete;
};

} // namespace stratos::security

#endif // STRATOS_SECURITY_AUTHMANAGER_HPP
