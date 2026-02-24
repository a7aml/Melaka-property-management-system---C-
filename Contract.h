#ifndef CONTRACT_H
#define CONTRACT_H

#include <cppconn/connection.h>
#include <string>
#include <stdexcept>
#include <iostream>

using namespace std;

class Contract {
private:
    // Helper functions for validation and input handling
    int getSafeIntInput(const string& prompt);
    double getSafeDoubleInput(const string& prompt);
    bool isValidDate(const string& date);
    string calculateEndDate(const string& startDate, int months);

public:
    // Create a new contract with comprehensive validation
    void createContract(sql::Connection* con);

    // Renew an existing contract with validation
    void renewContract(sql::Connection* con);

    // Terminate an active contract with confirmation
    void terminateContract(sql::Connection* con);

    // View all contracts with enhanced formatting
    void viewContracts(sql::Connection* con);
};

#endif // CONTRACT_H