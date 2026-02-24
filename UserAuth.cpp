#include "UserAuth.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iostream>

UserAuth::UserAuth(sql::Connection* connection) {
    con = connection;
    referenceID = -1;
    role = "";
}

bool UserAuth::registerUser(const std::string& email, const std::string& password, const std::string& role) {
    // Input validation
    if (email.empty() || password.empty() || role.empty()) {
        std::cerr << "Registration failed: Email, password, and role cannot be empty" << std::endl;
        return false;
    }

    if (role != "tenant" && role != "employee") {
        std::cerr << "Registration failed: Invalid role. Must be 'tenant' or 'employee'" << std::endl;
        return false;
    }

    if (!con) {
        std::cerr << "Registration failed: Database connection is null" << std::endl;
        return false;
    }

    sql::PreparedStatement* ps = nullptr;
    sql::PreparedStatement* getID = nullptr;
    sql::PreparedStatement* userPS = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        int refID = -1;

        if (role == "tenant") {
            ps = con->prepareStatement("INSERT INTO tenant (Name, Email, Phone) VALUES ('New Tenant', ?, '')");
            if (!ps) {
                std::cerr << "Registration failed: Could not prepare tenant insert statement" << std::endl;
                return false;
            }

            ps->setString(1, email);
            int affected = ps->executeUpdate();
            if (affected == 0) {
                std::cerr << "Registration failed: Could not insert tenant record" << std::endl;
                delete ps;
                return false;
            }
            delete ps;
            ps = nullptr;

            getID = con->prepareStatement("SELECT TenantID FROM tenant WHERE Email = ?");
            if (!getID) {
                std::cerr << "Registration failed: Could not prepare tenant ID query" << std::endl;
                return false;
            }

            getID->setString(1, email);
            res = getID->executeQuery();
            if (!res) {
                std::cerr << "Registration failed: Could not execute tenant ID query" << std::endl;
                delete getID;
                return false;
            }

            if (res->next()) {
                refID = res->getInt("TenantID");
            }
            else {
                std::cerr << "Registration failed: Could not retrieve tenant ID" << std::endl;
                delete res;
                delete getID;
                return false;
            }
            delete res;
            res = nullptr;
            delete getID;
            getID = nullptr;
        }
        else if (role == "employee") {
            ps = con->prepareStatement("INSERT INTO employee (Name, Email, Phone) VALUES ('New Employee', ?, '')");
            if (!ps) {
                std::cerr << "Registration failed: Could not prepare employee insert statement" << std::endl;
                return false;
            }

            ps->setString(1, email);
            int affected = ps->executeUpdate();
            if (affected == 0) {
                std::cerr << "Registration failed: Could not insert employee record" << std::endl;
                delete ps;
                return false;
            }
            delete ps;
            ps = nullptr;

            getID = con->prepareStatement("SELECT EmployID FROM employee WHERE Email = ?");
            if (!getID) {
                std::cerr << "Registration failed: Could not prepare employee ID query" << std::endl;
                return false;
            }

            getID->setString(1, email);
            res = getID->executeQuery();
            if (!res) {
                std::cerr << "Registration failed: Could not execute employee ID query" << std::endl;
                delete getID;
                return false;
            }

            if (res->next()) {
                refID = res->getInt("EmployID");
            }
            else {
                std::cerr << "Registration failed: Could not retrieve employee ID" << std::endl;
                delete res;
                delete getID;
                return false;
            }
            delete res;
            res = nullptr;
            delete getID;
            getID = nullptr;
        }

        if (refID == -1) {
            std::cerr << "Registration failed: Invalid reference ID" << std::endl;
            return false;
        }

        userPS = con->prepareStatement("INSERT INTO users (Email, Password, Role, ReferenceID) VALUES (?, ?, ?, ?)");
        if (!userPS) {
            std::cerr << "Registration failed: Could not prepare user insert statement" << std::endl;
            return false;
        }

        userPS->setString(1, email);
        userPS->setString(2, password);
        userPS->setString(3, role);
        userPS->setInt(4, refID);

        int userAffected = userPS->executeUpdate();
        if (userAffected == 0) {
            std::cerr << "Registration failed: Could not insert user record" << std::endl;
            delete userPS;
            return false;
        }

        delete userPS;
        return true;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Registration failed - SQL Error: " << e.what()
            << " (Error code: " << e.getErrorCode() << ")" << std::endl;

        // Clean up resources in case of exception
        if (res) delete res;
        if (ps) delete ps;
        if (getID) delete getID;
        if (userPS) delete userPS;

        return false;
    }
    catch (std::exception& e) {
        std::cerr << "Registration failed - General Error: " << e.what() << std::endl;

        // Clean up resources
        if (res) delete res;
        if (ps) delete ps;
        if (getID) delete getID;
        if (userPS) delete userPS;

        return false;
    }
    catch (...) {
        std::cerr << "Registration failed: Unknown error occurred" << std::endl;

        // Clean up resources
        if (res) delete res;
        if (ps) delete ps;
        if (getID) delete getID;
        if (userPS) delete userPS;

        return false;
    }
}

bool UserAuth::login(const std::string& email, const std::string& password) {
    // Input validation
    if (email.empty() || password.empty()) {
        std::cerr << "Login failed: Email and password cannot be empty" << std::endl;
        return false;
    }

    if (!con) {
        std::cerr << "Login failed: Database connection is null" << std::endl;
        return false;
    }

    sql::PreparedStatement* ps = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        ps = con->prepareStatement("SELECT Role, ReferenceID FROM users WHERE Email = ? AND Password = ?");
        if (!ps) {
            std::cerr << "Login failed: Could not prepare login statement" << std::endl;
            return false;
        }

        ps->setString(1, email);
        ps->setString(2, password);
        res = ps->executeQuery();

        if (!res) {
            std::cerr << "Login failed: Could not execute login query" << std::endl;
            delete ps;
            return false;
        }

        if (res->next()) {
            std::string tempRole = res->getString("Role");
            int tempRefID = res->getInt("ReferenceID");

            // Validate retrieved data
            if (tempRole.empty() || tempRefID <= 0) {
                std::cerr << "Login failed: Invalid user data retrieved" << std::endl;
                delete res;
                delete ps;
                return false;
            }

            role = tempRole;
            referenceID = tempRefID;

            delete res;
            delete ps;
            return true;
        }
        else {
            // No matching user found
            delete res;
            delete ps;
            return false; // Don't reveal why login failed for security
        }
    }
    catch (sql::SQLException& e) {
        std::cerr << "Login failed - SQL Error: " << e.what()
            << " (Error code: " << e.getErrorCode() << ")" << std::endl;

        // Clean up resources
        if (res) delete res;
        if (ps) delete ps;

        return false;
    }
    catch (std::exception& e) {
        std::cerr << "Login failed - General Error: " << e.what() << std::endl;

        // Clean up resources
        if (res) delete res;
        if (ps) delete ps;

        return false;
    }
    catch (...) {
        std::cerr << "Login failed: Unknown error occurred" << std::endl;

        // Clean up resources  
        if (res) delete res;
        if (ps) delete ps;

        return false;
    }
}

std::string UserAuth::getRole() {
    return role;
}

int UserAuth::getReferenceID() {
    return referenceID;
}