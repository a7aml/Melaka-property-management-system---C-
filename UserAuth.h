#ifndef USERAUTH_H
#define USERAUTH_H

#include <string>
#include <cppconn/connection.h>

class UserAuth {
private:
    sql::Connection* con;
    std::string role;
    int referenceID;

public:
    UserAuth(sql::Connection* connection);
    bool registerUser(const std::string& email, const std::string& password, const std::string& role);
    bool login(const std::string& email, const std::string& password);
    std::string getRole();
    int getReferenceID();
};

#endif
