#include "Contract.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <regex>
#include <limits>

using namespace std;

// Helper function to safely get integer input
int Contract::getSafeIntInput(const string& prompt) {
    int value;
    cout << prompt;

    while (!(cin >> value)) {
        cout << "❌ Invalid input. Please enter a valid number: ";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

    if (value <= 0) {
        throw invalid_argument("Value must be a positive number");
    }

    return value;
}

// Helper function to safely get double input
double Contract::getSafeDoubleInput(const string& prompt) {
    double value;
    cout << prompt;

    while (!(cin >> value)) {
        cout << "❌ Invalid input. Please enter a valid number: ";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

    if (value <= 0) {
        throw invalid_argument("Value must be a positive number");
    }

    return value;
}

// Helper function to validate date format
bool Contract::isValidDate(const string& date) {
    const regex datePattern(R"(^\d{4}-\d{2}-\d{2}$)");
    if (!regex_match(date, datePattern)) {
        return false;
    }

    // Additional validation for valid date ranges
    int year, month, day;
    char dash1, dash2;
    stringstream ss(date);
    if (!(ss >> year >> dash1 >> month >> dash2 >> day) || dash1 != '-' || dash2 != '-') {
        return false;
    }

    if (year < 1900 || year > 2100 || month < 1 || month > 12 || day < 1 || day > 31) {
        return false;
    }

    // Basic month/day validation
    if (month == 2 && day > 29) return false;
    if ((month == 4 || month == 6 || month == 9 || month == 11) && day > 30) return false;

    return true;
}

// Helper function to calculate end date
string Contract::calculateEndDate(const string& startDate, int months) {
    int year, month, day;
    char dash1, dash2;
    stringstream ss(startDate);

    if (!(ss >> year >> dash1 >> month >> dash2 >> day) || dash1 != '-' || dash2 != '-') {
        throw invalid_argument("Invalid start date format");
    }

    month += months;
    while (month > 12) {
        month -= 12;
        year++;
    }

    // Adjust day for month boundaries
    if (day > 28 && month == 2) day = 28;
    else if (day > 30 && (month == 4 || month == 6 || month == 9 || month == 11)) day = 30;

    char buffer[11];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", year, month, day);
    return string(buffer);
}

void Contract::createContract(sql::Connection* con) {
    if (!con) {
        cerr << "❌ Database connection is null\n";
        return;
    }

    cout << "\n--- Create Contract ---\n";

    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        // Get and validate inputs
        int propertyID = getSafeIntInput("Enter Property ID: ");
        int tenantID = getSafeIntInput("Enter Tenant ID: ");
        int employeeID = getSafeIntInput("Enter Employee ID: ");

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "Enter Start Date (YYYY-MM-DD): ";
        string startDate;
        getline(cin, startDate);

        if (!isValidDate(startDate)) {
            throw invalid_argument("Invalid date format. Please use YYYY-MM-DD format");
        }

        int months = getSafeIntInput("Enter Number of Months: ");
        if (months > 120) { // Max 10 years
            throw invalid_argument("Contract duration cannot exceed 120 months");
        }

        // Calculate end date
        string endDate = calculateEndDate(startDate, months);

        // Verify property exists and get rent amount
        stmt = con->prepareStatement("SELECT RentAmount FROM property WHERE PropertyID = ?");
        if (!stmt) {
            throw runtime_error("Failed to prepare property check statement");
        }

        stmt->setInt(1, propertyID);
        res = stmt->executeQuery();

        if (!res->next()) {
            throw runtime_error("Property with ID " + to_string(propertyID) + " not found");
        }

        double rentAmount = res->getDouble("RentAmount");
        if (rentAmount <= 0) {
            throw runtime_error("Invalid rent amount for property");
        }

        delete res; res = nullptr;
        delete stmt; stmt = nullptr;

        // Check if property already has an active contract (PRIORITY CHECK)
        stmt = con->prepareStatement(
            "SELECT c.ContractID, t.Name as TenantName, c.StartDate, c.EndDate "
            "FROM contract c "
            "JOIN tenant_new t ON c.TenantID = t.TenantID "
            "WHERE c.PropertyID = ? AND c.IsActive = 1"
        );
        if (!stmt) {
            throw runtime_error("Failed to prepare property contract check statement");
        }

        stmt->setInt(1, propertyID);
        res = stmt->executeQuery();

        if (res->next()) {
            int existingContractID = res->getInt("ContractID");
            string existingTenantName = res->getString("TenantName");
            string existingStartDate = res->getString("StartDate");
            string existingEndDate = res->getString("EndDate");

            delete res; res = nullptr;
            delete stmt; stmt = nullptr;

            cout << "\n❌ CANNOT CREATE CONTRACT ❌\n";
            cout << "Property ID " << propertyID << " already has an active contract!\n";
            cout << "\n--- Existing Contract Details ---\n";
            cout << "Contract ID: " << existingContractID << "\n";
            cout << "Current Tenant: " << existingTenantName << "\n";
            cout << "Contract Period: " << existingStartDate << " to " << existingEndDate << "\n";
            cout << "\nPlease choose a different property or wait until the current contract expires.\n";
            return;
        }

        delete res; res = nullptr;
        delete stmt; stmt = nullptr;

        // Verify tenant exists
        stmt = con->prepareStatement("SELECT Name FROM tenant_new WHERE TenantID = ?");
        if (!stmt) {
            throw runtime_error("Failed to prepare tenant check statement");
        }

        stmt->setInt(1, tenantID);
        res = stmt->executeQuery();

        if (!res->next()) {
            throw runtime_error("Tenant with ID " + to_string(tenantID) + " not found");
        }

        string tenantName = res->getString("Name");
        delete res; res = nullptr;
        delete stmt; stmt = nullptr;

        // Verify employee exists
        stmt = con->prepareStatement("SELECT Name FROM employee WHERE EmployID = ?");
        if (!stmt) {
            throw runtime_error("Failed to prepare employee check statement");
        }

        stmt->setInt(1, employeeID);
        res = stmt->executeQuery();

        if (!res->next()) {
            throw runtime_error("Employee with ID " + to_string(employeeID) + " not found");
        }

        string employeeName = res->getString("Name");
        delete res; res = nullptr;
        delete stmt; stmt = nullptr;

        // Check if this specific tenant already has an active contract for this property
        // (This is a secondary check - mainly for data integrity)
        stmt = con->prepareStatement(
            "SELECT ContractID FROM contract WHERE TenantID = ? AND PropertyID = ? AND IsActive = 1"
        );
        if (!stmt) {
            throw runtime_error("Failed to prepare tenant-property contract check statement");
        }

        stmt->setInt(1, tenantID);
        stmt->setInt(2, propertyID);
        res = stmt->executeQuery();

        if (res->next()) {
            int existingContractID = res->getInt("ContractID");
            delete res; res = nullptr;
            delete stmt; stmt = nullptr;

            cout << "\n❌ DUPLICATE CONTRACT DETECTED ❌\n";
            cout << "This tenant already has an active contract (ID: " << existingContractID
                << ") for this property!\n";
            return;
        }

        delete res; res = nullptr;
        delete stmt; stmt = nullptr;

        // Additional check: Verify tenant doesn't have too many active contracts
        stmt = con->prepareStatement(
            "SELECT COUNT(*) as ActiveContracts FROM contract WHERE TenantID = ? AND IsActive = 1"
        );
        if (!stmt) {
            throw runtime_error("Failed to prepare tenant active contracts check statement");
        }

        stmt->setInt(1, tenantID);
        res = stmt->executeQuery();

        int activeContractsCount = 0;
        if (res->next()) {
            activeContractsCount = res->getInt("ActiveContracts");
        }

        delete res; res = nullptr;
        delete stmt; stmt = nullptr;

        // Warn if tenant has many active contracts (optional business rule)
        if (activeContractsCount >= 3) {
            cout << "\n⚠️  WARNING: This tenant already has " << activeContractsCount
                << " active contracts.\n";
            cout << "Continue with contract creation? (y/N): ";
            char continueChoice;
            cin >> continueChoice;
            if (tolower(continueChoice) != 'y') {
                cout << "❌ Contract creation cancelled.\n";
                return;
            }
        }

        // Confirm contract creation
        cout << "\n--- Contract Details ---\n";
        cout << "Tenant: " << tenantName << " (ID: " << tenantID << ")\n";
        cout << "Property ID: " << propertyID << "\n";
        cout << "Employee: " << employeeName << " (ID: " << employeeID << ")\n";
        cout << "Start Date: " << startDate << "\n";
        cout << "End Date: " << endDate << "\n";
        cout << "Rent Amount: $" << fixed << setprecision(2) << rentAmount << "\n";
        cout << "Duration: " << months << " months\n";

        if (activeContractsCount > 0) {
            cout << "Note: Tenant has " << activeContractsCount << " other active contract(s)\n";
        }

        cout << "\nConfirm contract creation? (y/N): ";

        char confirm;
        cin >> confirm;

        if (tolower(confirm) != 'y') {
            cout << "❌ Contract creation cancelled.\n";
            return;
        }

        // Insert new contract
        stmt = con->prepareStatement(
            "INSERT INTO contract (StartDate, EndDate, RentAmount, IsActive, PropertyID, TenantID, EmployeeID) "
            "VALUES (?, ?, ?, 1, ?, ?, ?)"
        );

        if (!stmt) {
            throw runtime_error("Failed to prepare contract insertion statement");
        }

        stmt->setString(1, startDate);
        stmt->setString(2, endDate);
        stmt->setDouble(3, rentAmount);
        stmt->setInt(4, propertyID);
        stmt->setInt(5, tenantID);
        stmt->setInt(6, employeeID);

        int affectedRows = stmt->executeUpdate();

        if (affectedRows == 0) {
            throw runtime_error("Failed to create contract - no rows affected");
        }

        // Get the ID of the newly created contract
        stmt = con->prepareStatement("SELECT LAST_INSERT_ID() as NewContractID");
        res = stmt->executeQuery();

        int newContractID = 0;
        if (res->next()) {
            newContractID = res->getInt("NewContractID");
        }

        cout << "\n✅ CONTRACT CREATED SUCCESSFULLY! ✅\n";
        cout << "   Contract ID: " << newContractID << "\n";
        cout << "   Tenant: " << tenantName << "\n";
        cout << "   Property ID: " << propertyID << "\n";
        cout << "   Duration: " << startDate << " to " << endDate << "\n";
        cout << "   Rent Amount: $" << fixed << setprecision(2) << rentAmount << "\n";
        cout << "   Managed by Employee: " << employeeName << "\n";
    }
    catch (const invalid_argument& e) {
        cerr << "❌ Validation Error: " << e.what() << endl;
    }
    catch (const sql::SQLException& e) {
        cerr << "❌ Database Error: " << e.what() << " (Error Code: " << e.getErrorCode() << ")" << endl;

        // Handle specific SQL error codes
        if (e.getErrorCode() == 1062) { // Duplicate entry error
            cerr << "   This might be due to a duplicate contract. Please check existing contracts." << endl;
        }
    }
    catch (const runtime_error& e) {
        cerr << "❌ Runtime Error: " << e.what() << endl;
    }
    catch (const exception& e) {
        cerr << "❌ Unexpected Error: " << e.what() << endl;
    }
    catch (...) {
        cerr << "❌ Unknown error occurred while creating contract" << endl;
    }

    // Cleanup
    if (res) {
        try {
            res->close();
        }
        catch (...) {}
        delete res;
    }
    if (stmt) {
        try {
            stmt->close();
        }
        catch (...) {}
        delete stmt;
    }
}
void Contract::renewContract(sql::Connection* con) {
    if (!con) {
        cerr << "❌ Database connection is null\n";
        return;
    }

    cout << "\n--- Renew Contract ---\n";

    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        int contractID = getSafeIntInput("Enter Contract ID to renew: ");
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // Check if contract exists and is active
        stmt = con->prepareStatement(
            "SELECT c.StartDate, c.EndDate, c.RentAmount, t.Name as TenantName, c.PropertyID "
            "FROM contract c JOIN tenant_new t ON c.TenantID = t.TenantID "
            "WHERE c.ContractID = ? AND c.IsActive = 1"
        );

        if (!stmt) {
            throw runtime_error("Failed to prepare contract check statement");
        }

        stmt->setInt(1, contractID);
        res = stmt->executeQuery();

        if (!res->next()) {
            throw runtime_error("No active contract found with ID " + to_string(contractID));
        }

        string currentStartDate = res->getString("StartDate");
        string currentEndDate = res->getString("EndDate");
        double rentAmount = res->getDouble("RentAmount");
        string tenantName = res->getString("TenantName");
        int propertyID = res->getInt("PropertyID");

        delete res; res = nullptr;
        delete stmt; stmt = nullptr;

        // Display current contract info
        cout << "\n--- Current Contract Details ---\n";
        cout << "Contract ID: " << contractID << "\n";
        cout << "Tenant: " << tenantName << "\n";
        cout << "Property ID: " << propertyID << "\n";
        cout << "Current End Date: " << currentEndDate << "\n";
        cout << "Rent Amount: $" << fixed << setprecision(2) << rentAmount << "\n";

        cout << "\nEnter new End Date (YYYY-MM-DD): ";
        string newEndDate;
        getline(cin, newEndDate);

        if (!isValidDate(newEndDate)) {
            throw invalid_argument("Invalid date format. Please use YYYY-MM-DD format");
        }

        // Validate that new end date is after current end date
        if (newEndDate <= currentEndDate) {
            throw invalid_argument("New end date must be after current end date (" + currentEndDate + ")");
        }

        // Confirm renewal
        cout << "\nConfirm contract renewal from " << currentEndDate << " to " << newEndDate << "? (y/N): ";
        char confirm;
        cin >> confirm;

        if (tolower(confirm) != 'y') {
            cout << "❌ Contract renewal cancelled.\n";
            return;
        }

        // Update contract
        stmt = con->prepareStatement(
            "UPDATE contract SET EndDate = ? WHERE ContractID = ? AND IsActive = 1"
        );

        if (!stmt) {
            throw runtime_error("Failed to prepare contract update statement");
        }

        stmt->setString(1, newEndDate);
        stmt->setInt(2, contractID);

        int affected = stmt->executeUpdate();

        if (affected == 0) {
            throw runtime_error("Failed to renew contract - no rows affected");
        }

        cout << "✅ Contract renewed successfully!\n";
        cout << "   New End Date: " << newEndDate << "\n";
    }
    catch (const invalid_argument& e) {
        cerr << "❌ Validation Error: " << e.what() << endl;
    }
    catch (const sql::SQLException& e) {
        cerr << "❌ Database Error: " << e.what() << " (Error Code: " << e.getErrorCode() << ")" << endl;
    }
    catch (const runtime_error& e) {
        cerr << "❌ Runtime Error: " << e.what() << endl;
    }
    catch (const exception& e) {
        cerr << "❌ Unexpected Error: " << e.what() << endl;
    }
    catch (...) {
        cerr << "❌ Unknown error occurred while renewing contract" << endl;
    }

    // Cleanup
    if (res) delete res;
    if (stmt) delete stmt;
}

void Contract::terminateContract(sql::Connection* con) {
    if (!con) {
        cerr << " Database connection is null\n";
        return;
    }

    cout << "\n--- Terminate Contract ---\n";

    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        int contractID = getSafeIntInput("Enter Contract ID to terminate: ");

        // Check if contract exists and get details
        stmt = con->prepareStatement(
            "SELECT c.StartDate, c.EndDate, c.RentAmount, c.IsActive, t.Name as TenantName, c.PropertyID "
            "FROM contract c JOIN tenant_new t ON c.TenantID = t.TenantID "
            "WHERE c.ContractID = ?"
        );

        if (!stmt) {
            throw runtime_error("Failed to prepare contract check statement");
        }

        stmt->setInt(1, contractID);
        res = stmt->executeQuery();

        if (!res->next()) {
            throw runtime_error("Contract with ID " + to_string(contractID) + " not found");
        }

        bool isActive = res->getBoolean("IsActive");
        if (!isActive) {
            throw runtime_error("Contract is already terminated");
        }

        string startDate = res->getString("StartDate");
        string endDate = res->getString("EndDate");
        double rentAmount = res->getDouble("RentAmount");
        string tenantName = res->getString("TenantName");
        int propertyID = res->getInt("PropertyID");

        delete res; res = nullptr;
        delete stmt; stmt = nullptr;

        // Display contract details
        cout << "\n--- Contract Details ---\n";
        cout << "Contract ID: " << contractID << "\n";
        cout << "Tenant: " << tenantName << "\n";
        cout << "Property ID: " << propertyID << "\n";
        cout << "Start Date: " << startDate << "\n";
        cout << "End Date: " << endDate << "\n";
        cout << "Rent Amount: $" << fixed << setprecision(2) << rentAmount << "\n";
        cout << "Status: Active\n";

        cout << "\nAre you sure you want to terminate this contract? (y/N): ";
        char confirm;
        cin >> confirm;

        if (tolower(confirm) != 'y') {
            cout << "❌ Contract termination cancelled.\n";
            return;
        }

        // Terminate contract
        stmt = con->prepareStatement(
            "UPDATE contract SET IsActive = 0 WHERE ContractID = ?"
        );

        if (!stmt) {
            throw runtime_error("Failed to prepare contract termination statement");
        }

        stmt->setInt(1, contractID);

        int affected = stmt->executeUpdate();

        if (affected == 0) {
            throw runtime_error("Failed to terminate contract - no rows affected");
        }

        cout << " Contract terminated successfully!\n";
    }
    catch (const invalid_argument& e) {
        cerr << " Validation Error: " << e.what() << endl;
    }
    catch (const sql::SQLException& e) {
        cerr << " Database Error: " << e.what() << " (Error Code: " << e.getErrorCode() << ")" << endl;
    }
    catch (const runtime_error& e) {
        cerr << "Runtime Error: " << e.what() << endl;
    }
    catch (const exception& e) {
        cerr << " Unexpected Error: " << e.what() << endl;
    }
    catch (...) {
        cerr << " Unknown error occurred while terminating contract" << endl;
    }

    // Cleanup
    if (res) delete res;
    if (stmt) delete stmt;
}

void Contract::viewContracts(sql::Connection* con) {
    if (!con) {
        cerr << "❌ Database connection is null\n";
        return;
    }

    cout << "\n--- Contract List ---\n";

    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        stmt = con->prepareStatement(
            "SELECT c.ContractID, c.StartDate, c.EndDate, c.RentAmount, c.IsActive, "
            "c.PropertyID, t.Name as TenantName, c.TenantID, c.EmployeeID "
            "FROM contract c "
            "LEFT JOIN tenant_new t ON c.TenantID = t.TenantID "
            "ORDER BY c.ContractID"
        );

        if (!stmt) {
            throw runtime_error("Failed to prepare contracts query statement");
        }

        res = stmt->executeQuery();

        if (!res) {
            throw runtime_error("Failed to execute contracts query");
        }

        bool hasRecords = false;
        cout << "----------------------------------------------------------------------------------------\n";
        cout << left << setw(6) << "ID"
            << setw(12) << "StartDate"
            << setw(12) << "EndDate"
            << setw(10) << "Rent"
            << setw(8) << "Active"
            << setw(8) << "PropID"
            << setw(20) << "Tenant"
            << setw(8) << "EmpID" << "\n";
        cout << "----------------------------------------------------------------------------------------\n";

        while (res->next()) {
            hasRecords = true;

            // Safely get tenant name
            string tenantName;
            try {
                if (!res->isNull("TenantName")) {
                    tenantName = res->getString("TenantName");
                }
                if (tenantName.empty()) {
                    tenantName = "N/A";
                }
            }
            catch (...) {
                tenantName = "N/A";
            }

            cout << left << setw(6) << res->getInt("ContractID")
                << setw(12) << res->getString("StartDate")
                << setw(12) << res->getString("EndDate")
                << setw(10) << fixed << setprecision(2) << res->getDouble("RentAmount")
                << setw(8) << (res->getBoolean("IsActive") ? "Yes" : "No")
                << setw(8) << res->getInt("PropertyID")
                << setw(20) << tenantName
                << setw(8) << res->getInt("EmployeeID") << "\n";
        }

        if (!hasRecords) {
            cout << "No contracts found in the system.\n";
        }

        cout << "----------------------------------------------------------------------------------------\n";
    }
    catch (const sql::SQLException& e) {
        cerr << "❌ Database Error: " << e.what() << " (Error Code: " << e.getErrorCode() << ")" << endl;
    }
    catch (const runtime_error& e) {
        cerr << "❌ Runtime Error: " << e.what() << endl;
    }
    catch (const exception& e) {
        cerr << "❌ Unexpected Error: " << e.what() << endl;
    }
    catch (...) {
        cerr << "❌ Unknown error occurred while viewing contracts" << endl;
    }

    // Cleanup
    if (res) delete res;
    if (stmt) delete stmt;
}