#ifndef TENANTLOGIN_H
#define TENANTLOGIN_H

#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/connection.h>
#include <string>
#include <chrono>

class TenantLogin {
private:
    sql::Connection* con;
    int loggedInTenantID;
    int loginAttempts;
    std::chrono::steady_clock::time_point lastAttemptTime;

    // Private helper methods
    bool checkRateLimit();
    void incrementFailedAttempts();
    bool verifyTenantExists(int tenantID);
    void logLoginAttempt(int tenantID, const std::string& email, bool success);

public:
    // Constructor and Destructor
    explicit TenantLogin(sql::Connection* connection);
    ~TenantLogin();

    // Delete copy constructor and assignment operator for safety
    TenantLogin(const TenantLogin&) = delete;
    TenantLogin& operator=(const TenantLogin&) = delete;

    // Core functionality
    bool login(const std::string& email, const std::string& password);
    void logout();
    bool isLoggedIn() const;
    int getLoggedInTenantID() const;

    // Additional security features
    bool changePassword(const std::string& currentPassword, const std::string& newPassword);
    bool isConnectionValid() const;
};

#endif // TENANTLOGIN_H