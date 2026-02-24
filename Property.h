#ifndef PROPERTY_H
#define PROPERTY_H

#include <string>
#include <cppconn/connection.h>

class Property {
private:
    int propertyID;
    std::string address;
    std::string type;
    double rentAmount;

    // Helper function to convert input to lowercase
    std::string toLowerCase(const std::string& input);

    // Function to validate property type
    bool isValidPropertyType(const std::string& type);

public:
    Property();
    void inputDetails();
    void addProperty(sql::Connection* con);
    void editProperty(sql::Connection* con);
    void deleteProperty(sql::Connection* con);
    void viewProperties(sql::Connection* con);
    void searchProperty(sql::Connection* con);  // Updated signature
};

#endif
