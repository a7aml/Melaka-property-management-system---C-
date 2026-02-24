#ifndef TENANT_H
#define TENANT_H

#include <iostream>
#include <string>
#include <stdexcept>
#include <iomanip>
#include <cppconn/driver.h>
#include <cppconn/connection.h>
#include <cppconn/exception.h>

using namespace std;

class Tenant {
private:
    string name;
    string email;
    string phone;

    // Enhanced validation helper functions
    bool isValidEmail(const string& email);
    bool isValidPhone(const string& phone);
    bool isValidName(const string& name);
    bool isValidPassword(const string& password);

    // Enhanced input helper functions
    string getSafeInput(const string& prompt, bool isRequired = true, int maxLength = 0);
    int getSafeIntInput(const string& prompt, int minValue = 1, int maxValue = 999999);

public:
    // Constructor
    Tenant();

    // Destructor (if needed for future enhancements)
    ~Tenant() = default;

    // Core CRUD operations
    void addTenant(sql::Connection* con);
    void editTenant(sql::Connection* con);
    void deleteTenant(sql::Connection* con);
    void viewTenants(sql::Connection* con);
    void searchTenant(sql::Connection* con);

    // Getter methods (if needed for accessing private members)
    string getName() const { return name; }
    string getEmail() const { return email; }
    string getPhone() const { return phone; }

    // Setter methods with validation (if needed)
    void setName(const string& newName);
    void setEmail(const string& newEmail);
    void setPhone(const string& newPhone);
};

#endif // TENANT_H