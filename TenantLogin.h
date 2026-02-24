#ifndef TENANTLOGIN_H
#define TENANTLOGIN_H

#include <string>
#include <cppconn/connection.h>

class TenantLogin {
private:
    sql::Connection* con;

public:
    TenantLogin(sql::Connection* connection);
    bool login(const std::string& email, const std::string& password);
    int getLoggedInTenantID(); // Return the ID of the logged in tenant

private:
    int loggedInTenantID;
};

#endif
