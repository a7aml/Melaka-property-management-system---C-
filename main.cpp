
#include "conn.h"
#include <cppconn/prepared_statement.h>
#include "Tenant.h"
#include "Contract.h"
#include "Property.h"
#include "Payment.h"
#include "Report.h"
#include "UserAuth.h"
#include <conio.h>  
#include "Dashboard.h"
#include <iomanip>  // For setw


using namespace std;

int choice;
const int width = 80;

void PropertyMenu(sql::Connection* con);
void TenantMenu(sql::Connection* con);
void ContractMenu(sql::Connection* con);
void PaymentMenu(sql::Connection* con);

void login();
void createAccount();
void showMainMenu();

void DashBoard(sql::Connection* con);

bool isValidName(const string& name);
bool isValidEmail(const string& email);
void tenantDashboard(sql::Connection* con, int tenantID);
string getPasswordInput();
bool isStrongPassword(string password);

void reportMenu11(sql::Connection* con);

void financialReports(sql::Connection* con);
void generatePaymentSummaryReport(sql::Connection* con);
void generateGroupedAnalysisReport(sql::Connection* con);
void generateDetailedPaymentReport(sql::Connection* con);
void generateSalesTrendsReport(sql::Connection* con);
void generateTextBasedCharts(sql::Connection* con);
void generateMonthlyRevenueAnalysis(sql::Connection* con);
void generatePaymentCategoryChart(sql::Connection* con);

void operationalReports(sql::Connection* con);
void generateContractSummaryReport(sql::Connection* con);
void generatePropertyOccupancyAnalysis(sql::Connection* con);
void generateDetailedOperationalReport(sql::Connection* con);
void generateContractTrendsReport(sql::Connection* con);
void generateOperationalCharts(sql::Connection* con);
void generateLeaseExpirationReport(sql::Connection* con);
void generateEmployeePerformanceAnalysis(sql::Connection* con);
void generateContractStatusChart(sql::Connection* con);




int main() {
    sql::Connection* con = checkdatabase();
    if (con != nullptr) {

        
         showMainMenu();

            
    }

   

    return 0;
}


string getPasswordInput() {
    string password;
    char ch;
    while ((ch = _getch()) != '\r') { // Enter key
        if (ch == '\b') { // Backspace
            if (!password.empty()) {
                cout << "\b \b";
                password.pop_back();
            }
        }
        else {
            password.push_back(ch);
            cout << '*';
        }
    }
    cout << endl;
    return password;
}


//loging and create account functions
void login() {
    string email, password;

    cout << "\n--- Login ---" << endl;

    // Email input and validation
    cout << "Email: ";
    cin >> email;

    // Remove extra spaces or newline issues
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (!isValidEmail(email)) {
        cout << " Invalid email format. Please enter a valid email (e.g., user@example.com).\n";
        return;
    }
    cout << "Password: ";

    // Password input and validation
    password = getPasswordInput();

    if (password.empty()) {
        cout << " Password cannot be empty. Please try again.\n";
        return;
    }

    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        con = checkdatabase();

        // Try login as employee
        pstmt = con->prepareStatement("SELECT * FROM employee WHERE Email = ? AND Password = ?");
        pstmt->setString(1, email);
        pstmt->setString(2, password);
        res = pstmt->executeQuery();

        if (res->next()) {
            cout << " Login successful! Welcome, " << res->getString("Name") << " (Employee)!\n";
            DashBoard(con);
        }
        else {
            // Clear and reuse pstmt/res
            delete res;
            delete pstmt;

            // Try login as tenant
            pstmt = con->prepareStatement("SELECT * FROM tenant_new WHERE Email = ? AND Password = ?");
            pstmt->setString(1, email);
            pstmt->setString(2, password);
            res = pstmt->executeQuery();

            if (res->next()) {
                cout << " Login successful! Welcome, " << res->getString("Name") << " (Tenant)!\n";
                tenantDashboard(con, res->getInt("TenantID"));
            }
            else {
                cout << " Invalid email or password. Please check your credentials.\n";
            }
        }
    }
    catch (sql::SQLException& e) {
        cerr << "Database error during login: " << e.what() << endl;
    }
    catch (exception& e) {
        cerr << " Unexpected error: " << e.what() << endl;
    }

    // Clean up
    if (res) delete res;
    if (pstmt) delete pstmt;
    if (con) delete con;
}
bool isValidName(const string& name) {
    // Check if name is empty or contains only whitespace
    if (name.empty() || name.find_first_not_of(" \t\n\r") == string::npos) {
        return false;
    }

    // Check if name contains only letters, spaces, hyphens, and apostrophes
    for (char c : name) {
        if (!isalpha(c) && c != ' ' && c != '-' && c != '\'') {
            return false;
        }
    }

    // Check if name has at least one letter (not just spaces/punctuation)
    bool hasLetter = false;
    for (char c : name) {
        if (isalpha(c)) {
            hasLetter = true;
            break;
        }
    }

    return hasLetter;
}

void createAccount() {
    string name, email, password, phone;
    int userType;

    cout << "\n--- Create Account ---" << endl;
    cout << "Choose user type:\n";
    cout << "1. Employee\n";
    cout << "2. Tenant\n";
    cout << "Enter choice (1 or 2): ";
    cin >> userType;

    if (userType != 1 && userType != 2) {
        cout << " Invalid choice.\n";
        return;
    }

    cin.ignore();

    // Name validation with loop
    while (true) {
        cout << "Enter your Name: ";
        getline(cin, name);

        if (isValidName(name)) {
            break;
        }
        else {
            cout << " Invalid name. Please enter a valid name (letters, spaces, hyphens, apostrophes only).\n";
            cout << "Press Enter to try again...";
            cin.get();
        }
    }

    // Email validation with loop
    while (true) {
        cout << "Enter a valid Email: ";
        cin >> email;

        if (isValidEmail(email)) {
            break;
        }
        else {
            cout << " Invalid email format. Please enter a valid email address.\n";
            cout << "Press Enter to try again...";
            cin.ignore();
            cin.get();
        }
    }

    // Password validation (existing logic)
    while (true) {
        string anything;
        cout << "Create a Password (min 6 chars): ";
        password = getPasswordInput();
        if (isStrongPassword(password)) break;
        if (password == "") return;
        cout << "Password should be at least 1 upper, 1 lower, 1 digit and between 8-32 Try another.\nWant to continue enter anything";
        cin.ignore();
        getline(cin, anything);
        CLEAR_SCREEN();
    }

    // Phone number validation for tenants
    if (userType == 2) {
        while (true) {
            cout << "Enter your Phone Number: ";
            cin >> phone;

            // Basic phone validation - you can customize this based on your requirements
            if (!phone.empty() && phone.length() >= 10 && phone.length() <= 15) {
                bool isValidPhone = true;
                for (char c : phone) {
                    if (!isdigit(c) && c != '+' && c != '-' && c != ' ' && c != '(' && c != ')') {
                        isValidPhone = false;
                        break;
                    }
                }
                if (isValidPhone) break;
            }
            cout << " Invalid phone number format. Please enter a valid phone number.\n";
            cout << "Press Enter to try again...";
            cin.ignore();
            cin.get();
        }
    }

    sql::Connection* con = checkdatabase();
    sql::PreparedStatement* pstmt;

    try {
        if (userType == 1) {
            pstmt = con->prepareStatement("INSERT INTO employee (Name, Email, Password) VALUES (?, ?, ?)");
            pstmt->setString(1, name);
            pstmt->setString(2, email);
            pstmt->setString(3, password);
        }
        else {
            pstmt = con->prepareStatement("INSERT INTO tenant_new (Name, Email, Password, Phone) VALUES (?, ?, ?, ?)");
            pstmt->setString(1, name);
            pstmt->setString(2, email);
            pstmt->setString(3, password);
            pstmt->setString(4, phone);
        }

        pstmt->execute();
        cout << " Account created successfully as " << (userType == 1 ? "Employee" : "Tenant") << "!\n";
        delete pstmt;

        if (userType == 1) {
            DashBoard(con);
        }
        else {
            tenantDashboard(con, 1);
        }
    }
    catch (sql::SQLException& e) {
        if (e.getErrorCode() == 1062) {
            cout << " Email already exists. Please use another.\n";
        }
        else {
            cerr << " Error: " << e.what() << endl;
        }
        delete con;
        return;
    }

    delete con;
}bool isStrongPassword(string password) {
    bool hasUpper = any_of(password.begin(), password.end(), ::isupper);
    bool hasLower = any_of(password.begin(), password.end(), ::islower);
    bool hasDigit = any_of(password.begin(), password.end(), ::isdigit);
    return (password.length() >= 6) && hasUpper && hasDigit && hasLower && (password.length() <= 32);
}


//main menues
void showMainMenu() {
    int choice = 0; // Initialize choice

    while (true) { // Main loop
        cout << "=============================" << endl;
        cout << "     Welcome to Melaca Property Rental System.       " << endl;
        cout << "=============================" << endl;
        cout << "1. Login" << endl;
        cout << "2. Create Account" << endl;
        cout << "3. Exit" << endl;
        cout << "=============================" << endl;
        cout << "Enter your choice: ";

        // Check if input operation failed
        if (!(cin >> choice)) {
            // Clear error state
            cin.clear();
            // Discard invalid input
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Please enter a number (1-3).\n";
            continue; // Skip the rest of the loop iteration
        }

        // Clear any extra characters in the input buffer
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
        case 1:
            login();
            break;
        case 2:
            createAccount();
            break;
        case 3:
            cout << "Exiting... Goodbye!\n";
            exit(0);
        default:
            cout << "Invalid choice. Please enter a number between 1 and 3.\n";
        }
    }
}
void DashBoard(sql::Connection* con) {
    while (true) {  // Loop until valid input is received
        int dashboardChoice = 0;  // Initialize choice

        cout << "\n===============================" << endl;
        cout << "          DASHBOARD            " << endl;
        cout << "===============================" << endl;
        cout << "1. Property" << endl;
        cout << "2. Tenant" << endl;
        cout << "3. Contract" << endl;
        cout << "4. Payment" << endl;
        cout << "5. Report" << endl;
        cout << "6. Return to Main Menu" << endl;
        cout << "===============================" << endl;
        cout << "Enter your choice (1-6): ";

        // Check if input operation failed
        if (!(cin >> dashboardChoice)) {
            // Clear error state
            cin.clear();
            // Discard invalid input
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "\nInvalid input. Please enter a number between 1 and 6.\n\n";
            continue;  // Skip the rest of the loop iteration
        }

        // Clear any extra characters in the input buffer
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (dashboardChoice) {
        case 1:
            PropertyMenu(con);
            return;  // Return after menu operation
        case 2:
            TenantMenu(con);
            return;
        case 3:
            ContractMenu(con);
            return;
        case 4:
            PaymentMenu(con);
            return;
        case 5:
            reportMenu11(con);
            return;
        case 6:
            showMainMenu();
            return;
        default:
            cout << "\nInvalid choice. Please enter a number between 1 and 6.\n\n";
            // The loop will continue and prompt again
        }
    }
}
bool isValidEmail(const string& email) {
    return email.find('@') != string::npos && email.find('.') != string::npos;
}
void tenantDashboard(sql::Connection* con, int tenantID) {
    while (true) {  // Main loop for the dashboard
        int choice = 0;

        auto viewAvailableProperties = [&]() {
            try {
                sql::PreparedStatement* pstmt = con->prepareStatement(
                    "SELECT PropertyID, Address, Type, RentAmount "
                    "FROM property "
                    "WHERE PropertyID NOT IN ("
                    "  SELECT PropertyID FROM contract WHERE IsActive = 1)"
                );

                sql::ResultSet* res = pstmt->executeQuery();

                cout << "\n Available Properties (Not Currently Rented):\n";
                cout << left << setw(12) << "PropertyID"
                    << setw(20) << "Address"
                    << setw(15) << "Type"
                    << setw(12) << "RentAmount" << endl;
                cout << "---------------------------------------------------------------\n";

                bool found = false;
                while (res->next()) {
                    cout << left << setw(12) << res->getInt("PropertyID")
                        << setw(20) << res->getString("Address")
                        << setw(15) << res->getString("Type")
                        << setw(12) << res->getDouble("RentAmount") << endl;
                    found = true;
                }

                if (!found) {
                    cout << " No available properties found.\n";
                }

                delete res;
                delete pstmt;
            }
            catch (sql::SQLException& e) {
                cerr << " Error fetching available properties: " << e.what() << endl;
            }
            };

        auto viewTenantContracts = [&]() {
            try {
                sql::PreparedStatement* pstmt = con->prepareStatement(
                    "SELECT c.ContractID, c.StartDate, c.EndDate, c.RentAmount, p.Address AS PropertyAddress "
                    "FROM contract c JOIN property p ON c.PropertyID = p.PropertyID "
                    "WHERE c.TenantID = ? AND c.IsActive = 0"
                );
                pstmt->setInt(1, tenantID);

                sql::ResultSet* res = pstmt->executeQuery();

                cout << "\n Your Inactive Contracts:\n";
                cout << left << setw(12) << "ContractID"
                    << setw(15) << "Start"
                    << setw(15) << "End"
                    << setw(12) << "Amount"
                    << "Property Address" << endl;
                cout << "---------------------------------------------------------------\n";

                bool found = false;
                while (res->next()) {
                    cout << left << setw(12) << res->getInt("ContractID")
                        << setw(15) << res->getString("StartDate")
                        << setw(15) << res->getString("EndDate")
                        << setw(12) << res->getDouble("RentAmount")
                        << res->getString("PropertyAddress") << endl;
                    found = true;
                }

                if (!found) {
                    cout << "No inactive contracts found.\n";
                }

                delete pstmt;
                delete res;
            }
            catch (sql::SQLException& e) {
                cerr << " Error viewing contracts: " << e.what() << endl;
            }
            };

        auto payRent = [&]() {
            try {
                sql::PreparedStatement* pstmt = con->prepareStatement(
                    "SELECT c.ContractID, c.RentAmount, p.Address "
                    "FROM contract c JOIN property p ON c.PropertyID = p.PropertyID "
                    "WHERE c.TenantID = ? AND c.IsActive = 1"
                );
                pstmt->setInt(1, tenantID);
                sql::ResultSet* res = pstmt->executeQuery();

                if (!res->next()) {
                    cout << " You have no active contracts to pay for.\n";
                    delete res;
                    delete pstmt;
                    return;
                }

                int contractID = res->getInt("ContractID");
                double rentAmount = res->getDouble("RentAmount");
                string address = res->getString("Address");

                cout << "\n Property Address: " << address << endl;
                cout << " Monthly Rent: $" << fixed << setprecision(2) << rentAmount << endl;

                char confirm;
                while (true) {
                    cout << "Do you want to proceed with payment? (y/n): ";
                    cin >> confirm;
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    confirm = tolower(confirm);
                    if (confirm == 'y' || confirm == 'n') {
                        break;
                    }
                    cout << " Invalid input. Please enter 'y' or 'n'.\n";
                }

                if (confirm != 'y') {
                    cout << " Payment cancelled.\n";
                    delete res;
                    delete pstmt;
                    return;
                }

                sql::PreparedStatement* payStmt = con->prepareStatement(
                    "INSERT INTO payment (ContractID, Amount, PaymentDate) VALUES (?, ?, NOW())"
                );
                payStmt->setInt(1, contractID);
                payStmt->setDouble(2, rentAmount);
                int rowsAffected = payStmt->executeUpdate();

                if (rowsAffected > 0) {
                    cout << " Rent payment successful!\n";
                }
                else {
                    cout << " Payment failed.\n";
                }

                delete payStmt;
                delete res;
                delete pstmt;
            }
            catch (sql::SQLException& e) {
                cerr << " Error during rent payment: " << e.what() << endl;
            }
            };

        // Display menu
        cout << "\n========== Tenant Dashboard ==========\n";
        cout << "1. View Available Properties\n";
        cout << "2. View My Contracts\n";
        cout << "3. Pay Rent\n";
        cout << "4. Logout\n";
        cout << "======================================\n";
        cout << "Enter your choice (1-4): ";

        // Input validation
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "❌ Invalid input. Please enter a number between 1 and 4.\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
        case 1:
            viewAvailableProperties();
            break;
        case 2:
            viewTenantContracts();
            break;
        case 3:
            payRent();
            break;
        case 4:
            showMainMenu();
            return;  // Exit the function completely
        default:
            cout << "❌ Invalid choice. Please enter a number between 1 and 4.\n";
        }
    }
}


//Entities menus
void PropertyMenu(sql::Connection* con) {
    // Validate database connection
    if (!con) {
        cout << " Error: Database connection is null." << endl;
        return;
    }

    try {
        // Test database connection
        if (con->isClosed()) {
            cout << " Error: Database connection is closed." << endl;
            return;
        }
    }
    catch (const sql::SQLException& e) {
        cout << " Database connection error: " << e.what() << endl;
        return;
    }

    Property property;
    int propertyOption;

    while (true) {
        try {
            cout << "\n======== Property Menu ========" << endl;
            cout << "1. Add Property" << endl;
            cout << "2. Edit Property" << endl;
            cout << "3. Delete Property" << endl;
            cout << "4. View Properties" << endl;
            cout << "5. Search Property" << endl;
            cout << "6. Back to Dashboard" << endl;
            cout << "================================" << endl;
            cout << "Enter your choice: ";

            // Clear any previous input errors
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }

            cin >> propertyOption;

            // Check for input failure
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "❌ Invalid input. Please enter a number between 1 and 6." << endl;
                continue;
            }

            // Clear remaining input buffer
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            switch (propertyOption) {
            case 1:
                try {
                    property.addProperty(con);
                }
                catch (const sql::SQLException& e) {
                    cout << "❌ Database error while adding property: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << "❌ Error while adding property: " << e.what() << endl;
                }
                break;

            case 2:
                try {
                    property.editProperty(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while editing property: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while editing property: " << e.what() << endl;
                }
                break;

            case 3:
                try {
                    property.deleteProperty(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while deleting property: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while deleting property: " << e.what() << endl;
                }
                break;

            case 4:
                try {
                    property.viewProperties(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while viewing properties: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while viewing properties: " << e.what() << endl;
                }
                break;

            case 5:
                try {
                    property.searchProperty(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while searching property: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while searching property: " << e.what() << endl;
                }
                break;

            case 6:
                try {
                    DashBoard(con);
                    return; // Exit the function after returning to dashboard
                }
                catch (const exception& e) {
                    cout << " Error while returning to dashboard: " << e.what() << endl;
                    cout << "Staying in Property Menu..." << endl;
                }
                break;

            default:
                cout << " Invalid choice. Please enter a number between 1 and 6." << endl;
                break;
            }
        }
        catch (const exception& e) {
            cout << " Unexpected error in Property Menu: " << e.what() << endl;
            cout << "Returning to menu..." << endl;
        }
        catch (...) {
            cout << " Unknown error occurred. Returning to menu..." << endl;
        }
    }
}
void TenantMenu(sql::Connection* con) {
    // Validate database connection
    if (!con) {
        cout << " Error: Database connection is null." << endl;
        return;
    }

    try {
        // Test database connection
        if (con->isClosed()) {
            cout << " Error: Database connection is closed." << endl;
            return;
        }
    }
    catch (const sql::SQLException& e) {
        cout << " Database connection error: " << e.what() << endl;
        return;
    }

    Tenant tenant;
    int option;

    while (true) {
        try {
            cout << "\n======== Tenant Menu ========" << endl;
            cout << "1. Add Tenant" << endl;
            cout << "2. Edit Tenant" << endl;
            cout << "3. Delete Tenant" << endl;
            cout << "4. View Tenants" << endl;
            cout << "5. Search Tenant" << endl;
            cout << "6. Back to Dashboard" << endl;
            cout << "================================" << endl;
            cout << "Enter your choice: ";

            // Clear any previous input errors
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }

            cin >> option;

            // Check for input failure
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "❌ Invalid input. Please enter a number between 1 and 6." << endl;
                continue;
            }

            // Clear remaining input buffer
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            switch (option) {
            case 1:
                try {
                    tenant.addTenant(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while adding tenant: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while adding tenant: " << e.what() << endl;
                }
                break;

            case 2:
                try {
                    tenant.editTenant(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while editing tenant: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while editing tenant: " << e.what() << endl;
                }
                break;

            case 3:
                try {
                    tenant.deleteTenant(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while deleting tenant: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while deleting tenant: " << e.what() << endl;
                }
                break;

            case 4:
                try {
                    tenant.viewTenants(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while viewing tenants: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while viewing tenants: " << e.what() << endl;
                }
                break;

            case 5:
                try {
                    tenant.searchTenant(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while searching tenant: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while searching tenant: " << e.what() << endl;
                }
                break;

            case 6:
                try {
                    DashBoard(con);
                    return; // Exit the function after returning to dashboard
                }
                catch (const exception& e) {
                    cout << " Error while returning to dashboard: " << e.what() << endl;
                    cout << "Staying in Tenant Menu..." << endl;
                }
                break;

            default:
                cout << " Invalid choice. Please enter a number between 1 and 6." << endl;
                break;
            }
        }
        catch (const exception& e) {
            cout << " Unexpected error in Tenant Menu: " << e.what() << endl;
            cout << "Returning to menu..." << endl;
        }
        catch (...) {
            cout << " Unknown error occurred. Returning to menu..." << endl;
        }
    }
}
void ContractMenu(sql::Connection* con) {
    // Validate database connection
    if (!con) {
        cout << " Error: Database connection is null." << endl;
        return;
    }

    try {
        // Test database connection
        if (con->isClosed()) {
            cout << " Error: Database connection is closed." << endl;
            return;
        }
    }
    catch (const sql::SQLException& e) {
        cout << " Database connection error: " << e.what() << endl;
        return;
    }

    Contract contract;
    int contractOption;

    while (true) {
        try {
            cout << "\n======== Contract Menu ========" << endl;
            cout << "1. Create Contract" << endl;
            cout << "2. Renew Contract" << endl;
            cout << "3. Terminate Contract" << endl;
            cout << "4. View Contracts" << endl;
            cout << "5. Back to Dashboard" << endl;
            cout << "================================" << endl;
            cout << "Enter your choice: ";

            // Clear any previous input errors
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }

            cin >> contractOption;

            // Check for input failure
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "❌ Invalid input. Please enter a number between 1 and 5." << endl;
                continue;
            }

            // Clear remaining input buffer
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            switch (contractOption) {
            case 1:
                try {
                    contract.createContract(con);
                }
                catch (const sql::SQLException& e) {
                    cout << "❌ Database error while creating contract: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << "❌ Error while creating contract: " << e.what() << endl;
                }
                break;

            case 2:
                try {
                    contract.renewContract(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while renewing contract: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while renewing contract: " << e.what() << endl;
                }
                break;

            case 3:
                try {
                    contract.terminateContract(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while terminating contract: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while terminating contract: " << e.what() << endl;
                }
                break;

            case 4:
                try {
                    contract.viewContracts(con);
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while viewing contracts: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while viewing contracts: " << e.what() << endl;
                }
                break;

            case 5:
                try {
                    DashBoard(con);
                    return; // Exit the function after returning to dashboard
                }
                catch (const exception& e) {
                    cout << " Error while returning to dashboard: " << e.what() << endl;
                    cout << "Staying in Contract Menu..." << endl;
                }
                break;

            default:
                cout << " Invalid choice. Please enter a number between 1 and 5." << endl;
                break;
            }
        }
        catch (const exception& e) {
            cout << " Unexpected error in Contract Menu: " << e.what() << endl;
            cout << "Returning to menu..." << endl;
        }
        catch (...) {
            cout << " Unknown error occurred. Returning to menu..." << endl;
        }
    }
}
void PaymentMenu(sql::Connection* con) {
    // Validate database connection
    if (!con) {
        cout << " Error: Database connection is null." << endl;
        return;
    }

    try {
        // Test database connection
        if (con->isClosed()) {
            cout << " Error: Database connection is closed." << endl;
            return;
        }
    }
    catch (const sql::SQLException& e) {
        cout << " Database connection error: " << e.what() << endl;
        return;
    }

    Payment payment;
    int choice;

    while (true) {
        try {
            cout << "\n========== Payment Menu ==========" << endl;
            cout << "1. Add Payment" << endl;
            cout << "2. Edit Payment" << endl;
            cout << "3. Delete Payment" << endl;
            cout << "4. View All Payments" << endl;
            cout << "5. View Payments by Contract ID" << endl;
            cout << "6. Back to Dashboard" << endl;
            cout << "==================================" << endl;
            cout << "Enter your choice: ";

            // Clear any previous input errors
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }

            cin >> choice;

            // Check for input failure
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "❌ Invalid input. Please enter a number between 1 and 6." << endl;
                continue;
            }

            // Clear remaining input buffer
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            switch (choice) {
            case 1: {
                try {
                    int contractId, employeeId;
                    cout << "Enter Contract ID: ";
                    cin >> contractId;

                    if (cin.fail()) {
                        cin.clear();
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        cout << " Invalid Contract ID. Please enter a valid number." << endl;
                        break;
                    }

                    cout << "Enter Employee ID: ";
                    cin >> employeeId;

                    if (cin.fail()) {
                        cin.clear();
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        cout << " Invalid Employee ID. Please enter a valid number." << endl;
                        break;
                    }

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    payment = Payment(0, "", 0.0f, contractId, employeeId);
                    if (payment.create(con)) {
                    }
                    else {
                        cout << " Failed to add payment." << endl;
                    }
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while adding payment: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while adding payment: " << e.what() << endl;
                }
                break;
            }

            case 2: {
                try {
                    int id, contractId, employeeId;
                    cout << "Enter Payment ID to edit: ";
                    cin >> id;

                    if (cin.fail()) {
                        cin.clear();
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        cout << " Invalid Payment ID. Please enter a valid number." << endl;
                        break;
                    }

                    cout << "Enter New Contract ID: ";
                    cin >> contractId;

                    if (cin.fail()) {
                        cin.clear();
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        cout << " Invalid Contract ID. Please enter a valid number." << endl;
                        break;
                    }

                    cout << "Enter New Employee ID: ";
                    cin >> employeeId;

                    if (cin.fail()) {
                        cin.clear();
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        cout << "❌ Invalid Employee ID. Please enter a valid number." << endl;
                        break;
                    }

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    payment = Payment(id, "", 0.0f, contractId, employeeId);
                    if (payment.update(con)) {
                    }
                    else {
                        cout << " Failed to update payment." << endl;
                    }
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while updating payment: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while updating payment: " << e.what() << endl;
                }
                break;
            }

            case 3: {
                try {
                    int id;
                    cout << "Enter Payment ID to delete: ";
                    cin >> id;

                    if (cin.fail()) {
                        cin.clear();
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        cout << " Invalid Payment ID. Please enter a valid number." << endl;
                        break;
                    }

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    payment = Payment(id, "", 0.0f, 0, 0);
                    if (payment.remove(con)) {
                    }
                    else {
                        cout << " Failed to delete payment." << endl;
                    }
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while deleting payment: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while deleting payment: " << e.what() << endl;
                }
                break;
            }

            case 4: {
                try {
                    vector<Payment> allPayments = Payment::getAll(con);
                    if (allPayments.empty()) {
                        cout << " No payments found." << endl;
                    }
                    else {
                        cout << "\n========== All Payments ==========" << endl;
                        for (const auto& p : allPayments) {
                            cout << "ID: " << p.getPaymentID()
                                << " | Date: " << p.getPaymentDate()
                                << " | Amount: " << p.getAmount()
                                << " | Contract ID: " << p.getContractID()
                                << " | Employee ID: " << p.getEmployeeID() << endl;
                        }
                    }
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while viewing payments: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while viewing payments: " << e.what() << endl;
                }
                break;
            }

            case 5: {
                try {
                    int contractId;
                    cout << "Enter Contract ID: ";
                    cin >> contractId;

                    if (cin.fail()) {
                        cin.clear();
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        cout << " Invalid Contract ID. Please enter a valid number." << endl;
                        break;
                    }

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    vector<Payment> contractPayments = Payment::getByContractID(con, contractId);
                    if (contractPayments.empty()) {
                        cout << " No payments found for Contract ID: " << contractId << endl;
                    }
                    else {
                        cout << "\n========== Payments for Contract ID: " << contractId << " ==========" << endl;
                        for (const auto& p : contractPayments) {
                            cout << "ID: " << p.getPaymentID()
                                << " | Date: " << p.getPaymentDate()
                                << " | Amount: " << p.getAmount()
                                << " | Contract ID: " << p.getContractID()
                                << " | Employee ID: " << p.getEmployeeID() << endl;
                        }
                    }
                }
                catch (const sql::SQLException& e) {
                    cout << " Database error while viewing payments by contract: " << e.what() << endl;
                }
                catch (const exception& e) {
                    cout << " Error while viewing payments by contract: " << e.what() << endl;
                }
                break;
            }

            case 6:
                try {
                    DashBoard(con);
                    return; // Exit the function after returning to dashboard
                }
                catch (const exception& e) {
                    cout << " Error while returning to dashboard: " << e.what() << endl;
                    cout << "Staying in Payment Menu..." << endl;
                }
                break;

            default:
                cout << " Invalid choice. Please enter a number between 1 and 6." << endl;
                break;
            }
        }
        catch (const exception& e) {
            cout << " Unexpected error in Payment Menu: " << e.what() << endl;
            cout << "Returning to menu..." << endl;
        }
        catch (...) {
            cout << " Unknown error occurred. Returning to menu..." << endl;
        }
    }
}
void reportMenu11(sql::Connection* con) {
    if (!con) {
        std::cerr << " Error: Database connection is null.\n";
        return;
    }

    int choice;
    do {
        std::cout << "\n==========  Main Report Menu ==========\n";
        std::cout << "1. Financial Reports\n";
        std::cout << "2. Operational Reports\n";
        std::cout << "0. Exit Report Menu\n";
        std::cout << "=========================================\n";
        std::cout << "Enter your choice: ";

        // Input validation
        if (!(std::cin >> choice)) {
            std::cin.clear(); // Clear error flag
            std::cin.ignore(10000, '\n'); // Discard invalid input
            std::cout << " Invalid input. Please enter a number.\n";
            continue;
        }

        switch (choice) {

        case 1:
            CLEAR_SCREEN();
            financialReports(con);
            break;
        case 2:
            CLEAR_SCREEN();
            operationalReports(con);
            break;
        case 0:
            std::cout << " Exiting Report Menu.\n";
            break;
        default:
            std::cout << " Invalid choice. Please select a valid option.\n";
        }

    } while (choice != 0);
    DashBoard(con);
}

//financial report
void financialReports(sql::Connection* con)
{
    if (!con) {
        std::cerr << "\n Database connection is null.\n";
        return;
    }

    try {
        // Beautiful header with clean design
        std::cout << "\n";
        std::cout << "================================================================================\n";
        std::cout << "                    COMPREHENSIVE FINANCIAL ANALYSIS REPORT                    \n";
        std::cout << "================================================================================\n";
        std::cout << "\n   Generating detailed financial insights and analytics...\n";
        std::cout << "--------------------------------------------------------------------------------\n";

        // 1. COMPLEX CALCULATIONS - Unary Operations (COUNT, MAX)
        generatePaymentSummaryReport(con);

        // 2. GROUPING & AGGREGATION OPERATIONS (GROUP BY, SUM, AVG, COUNT, MIN, MAX)
        generateGroupedAnalysisReport(con);

        // 3. JOIN AND SUBQUERY OPERATIONS
        generateDetailedPaymentReport(con);

        // 4. SALES TRENDS ANALYSIS OVER TIME
        generateSalesTrendsReport(con);

        // 5. TEXT-BASED CHARTS AND SUMMARIES
        generateTextBasedCharts(con);

        // Beautiful footer
        std::cout << "\n";
        std::cout << "================================================================================\n";
        std::cout << "                     FINANCIAL ANALYSIS REPORT COMPLETED                       \n";
        std::cout << "                         Report Generated Successfully                          \n";
        std::cout << "================================================================================\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "\n SQL Error in Financial Reports: " << e.what()
            << " (Error Code: " << e.getErrorCode() << ")\n";
    }
    catch (const std::exception& e) {
        std::cerr << "\n System Error in Financial Reports: " << e.what() << "\n";
    }
    catch (...) {
        std::cerr << "\n Unknown error occurred in Financial Reports\n";
    }

    std::cout << "\n\n   Press Enter to continue...";
    string enter;
    cin.ignore();
    getline(cin, enter);

    CLEAR_SCREEN();
}
void generatePaymentSummaryReport(sql::Connection* con) {
    std::cout << "\n";
    std::cout << "   ___________________________________________________________________\n";
    std::cout << "  |                                                                   |\n";
    std::cout << "  |                    PAYMENT SUMMARY OVERVIEW                      |\n";
    std::cout << "  |                     (Statistical Analysis)                       |\n";
    std::cout << "  |___________________________________________________________________|\n\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        // Complex calculation using COUNT, MAX, MIN, AVG
        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                COUNT(*) as TotalPayments,
                MAX(Amount) as HighestPayment,
                MIN(Amount) as LowestPayment,
                AVG(Amount) as AveragePayment,
                SUM(Amount) as TotalRevenue
            FROM Payment
        )"));

        rs.reset(pstmt->executeQuery());

        if (rs->next()) {
            int totalPayments = rs->getInt("TotalPayments");
            double highestPayment = rs->getDouble("HighestPayment");
            double lowestPayment = rs->getDouble("LowestPayment");
            double averagePayment = rs->getDouble("AveragePayment");
            double totalRevenue = rs->getDouble("TotalRevenue");

            std::cout << "   +------------------------------------------------------------------+\n";
            std::cout << "   | METRIC                    | VALUE                                |\n";
            std::cout << "   +------------------------------------------------------------------+\n";
            std::cout << "   | Total Payments Count      | " << std::left << std::setw(32) << totalPayments << " |\n";
            std::cout << "   | Total Revenue Generated   | $" << std::left << std::setw(31) << std::fixed << std::setprecision(2) << totalRevenue << " |\n";
            std::cout << "   | Highest Single Payment    | $" << std::left << std::setw(31) << std::fixed << std::setprecision(2) << highestPayment << " |\n";
            std::cout << "   | Lowest Single Payment     | $" << std::left << std::setw(31) << std::fixed << std::setprecision(2) << lowestPayment << " |\n";
            std::cout << "   | Average Payment Amount    | $" << std::left << std::setw(31) << std::fixed << std::setprecision(2) << averagePayment << " |\n";
            std::cout << "   +------------------------------------------------------------------+\n";
        }

    }
    catch (const sql::SQLException& e) {
        std::cerr << "\n   Error in payment summary analysis: " << e.what() << "\n";
    }
}
void generateGroupedAnalysisReport(sql::Connection* con) {
    std::cout << "\n\n";
    std::cout << "   ___________________________________________________________________\n";
    std::cout << "  |                                                                   |\n";
    std::cout << "  |                 PROPERTY REVENUE ANALYSIS                        |\n";
    std::cout << "  |                 (Grouped Data Insights)                          |\n";
    std::cout << "  |___________________________________________________________________|\n\n";

    try {
        // Revenue by Property (GROUP BY with SUM, COUNT, AVG)
        std::cout << "   REVENUE BREAKDOWN BY PROPERTY:\n";
        std::cout << "   " << std::string(80, '=') << "\n";
        std::cout << "   " << std::left << std::setw(28) << "PROPERTY ADDRESS"
            << std::setw(12) << "PAYMENTS"
            << std::setw(18) << "TOTAL REVENUE"
            << std::setw(18) << "AVERAGE PAYMENT" << "\n";
        std::cout << "   " << std::string(80, '-') << "\n";

        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                pr.Address,
                COUNT(p.PaymentID) as PaymentCount,
                SUM(p.Amount) as TotalRevenue,
                AVG(p.Amount) as AvgPayment,
                MAX(p.Amount) as MaxPayment,
                MIN(p.Amount) as MinPayment
            FROM Payment p
            JOIN Contract c ON p.ContractID = c.ContractID
            JOIN property pr ON c.PropertyID = pr.PropertyID
            GROUP BY pr.PropertyID, pr.Address
            ORDER BY TotalRevenue DESC
        )"));

        rs.reset(pstmt->executeQuery());
        double grandTotal = 0.0;
        int propertyCount = 0;

        while (rs->next()) {
            std::string address = rs->getString("Address");
            int paymentCount = rs->getInt("PaymentCount");
            double totalRevenue = rs->getDouble("TotalRevenue");
            double avgPayment = rs->getDouble("AvgPayment");

            // Truncate long addresses
            if (address.length() > 25) {
                address = address.substr(0, 22) + "...";
            }

            std::cout << "   " << std::left << std::setw(28) << address
                << std::setw(12) << paymentCount
                << "$" << std::setw(17) << std::fixed << std::setprecision(2) << totalRevenue
                << "$" << std::setw(17) << std::fixed << std::setprecision(2) << avgPayment << "\n";

            grandTotal += totalRevenue;
            propertyCount++;
        }

        std::cout << "   " << std::string(80, '=') << "\n";
        std::cout << "   " << std::left << std::setw(28) << "GRAND TOTAL REVENUE:"
            << std::setw(12) << propertyCount << " properties"
            << "$" << std::setw(17) << std::fixed << std::setprecision(2) << grandTotal << "\n";
        std::cout << "   " << std::string(80, '=') << "\n";

        // Monthly Revenue Analysis
        generateMonthlyRevenueAnalysis(con);

    }
    catch (const sql::SQLException& e) {
        std::cerr << "\n   Error in property revenue analysis: " << e.what() << "\n";
    }
}
void generateDetailedPaymentReport(sql::Connection* con) {
    std::cout << "\n\n";
    std::cout << "   ___________________________________________________________________\n";
    std::cout << "  |                                                                   |\n";
    std::cout << "  |                 TOP PERFORMING PAYMENTS                          |\n";
    std::cout << "  |                 (Above Average Analysis)                         |\n";
    std::cout << "  |___________________________________________________________________|\n\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        // Complex JOIN with subquery to find payments above average
        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                p.PaymentID,
                p.PaymentDate,
                p.Amount,
                t.Name AS TenantName,
                pr.Address AS PropertyAddress,
                e.Name AS EmployeeName,
                CASE 
                    WHEN p.Amount > (SELECT AVG(Amount) FROM Payment) THEN 'Above Average'
                    WHEN p.Amount = (SELECT AVG(Amount) FROM Payment) THEN 'Average'
                    ELSE 'Below Average'
                END AS PaymentCategory
            FROM Payment p
            JOIN Contract c ON p.ContractID = c.ContractID
            JOIN tenant_new t ON c.TenantID = t.TenantID
            JOIN property pr ON c.PropertyID = pr.PropertyID
            JOIN employee e ON p.EmployeeID = e.EmployID
            WHERE p.Amount > (SELECT AVG(Amount) * 0.8 FROM Payment)
            ORDER BY p.Amount DESC
            LIMIT 10
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "   TOP 10 HIGHEST VALUE PAYMENTS:\n";
        std::cout << "   " << std::string(105, '=') << "\n";
        std::cout << "   " << std::left << std::setw(8) << "ID"
            << std::setw(12) << "DATE"
            << std::setw(12) << "AMOUNT"
            << std::setw(20) << "TENANT"
            << std::setw(25) << "PROPERTY"
            << std::setw(18) << "EMPLOYEE"
            << std::setw(15) << "CATEGORY" << "\n";
        std::cout << "   " << std::string(105, '-') << "\n";

        int rank = 1;
        while (rs->next()) {
            int paymentID = rs->getInt("PaymentID");
            std::string date = rs->getString("PaymentDate");
            double amount = rs->getDouble("Amount");
            std::string tenant = rs->getString("TenantName");
            std::string property = rs->getString("PropertyAddress");
            std::string employee = rs->getString("EmployeeName");
            std::string category = rs->getString("PaymentCategory");

            // Truncate long strings
            if (tenant.length() > 17) tenant = tenant.substr(0, 14) + "...";
            if (property.length() > 22) property = property.substr(0, 19) + "...";
            if (employee.length() > 15) employee = employee.substr(0, 12) + "...";

            std::cout << "   " << std::left << std::setw(8) << paymentID
                << std::setw(12) << date
                << "$" << std::setw(11) << std::fixed << std::setprecision(2) << amount
                << std::setw(20) << tenant
                << std::setw(25) << property
                << std::setw(18) << employee
                << std::setw(15) << category << "\n";
            rank++;
        }
        std::cout << "   " << std::string(105, '=') << "\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "\n   Error in detailed payment analysis: " << e.what() << "\n";
    }
}
void generateSalesTrendsReport(sql::Connection* con) {
    std::cout << "\n\n";
    std::cout << "   ___________________________________________________________________\n";
    std::cout << "  |                                                                   |\n";
    std::cout << "  |                    REVENUE TRENDS ANALYSIS                       |\n";
    std::cout << "  |                   (Time-Based Performance)                       |\n";
    std::cout << "  |___________________________________________________________________|\n\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        // Monthly trends with year-over-year comparison
        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                YEAR(PaymentDate) as PaymentYear,
                MONTH(PaymentDate) as PaymentMonth,
                MONTHNAME(PaymentDate) as MonthName,
                COUNT(*) as PaymentCount,
                SUM(Amount) as MonthlyRevenue,
                AVG(Amount) as AvgPayment
            FROM Payment
            GROUP BY YEAR(PaymentDate), MONTH(PaymentDate), MONTHNAME(PaymentDate)
            ORDER BY PaymentYear DESC, PaymentMonth DESC
            LIMIT 12
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "   MONTHLY PERFORMANCE OVERVIEW (Last 12 Months):\n";
        std::cout << "   " << std::string(70, '=') << "\n";
        std::cout << "   " << std::left << std::setw(8) << "YEAR"
            << std::setw(12) << "MONTH"
            << std::setw(12) << "PAYMENTS"
            << std::setw(18) << "REVENUE"
            << std::setw(18) << "AVG PAYMENT" << "\n";
        std::cout << "   " << std::string(70, '-') << "\n";

        double totalTrendRevenue = 0.0;
        int totalTrendPayments = 0;

        while (rs->next()) {
            int year = rs->getInt("PaymentYear");
            std::string monthName = rs->getString("MonthName");
            int paymentCount = rs->getInt("PaymentCount");
            double monthlyRevenue = rs->getDouble("MonthlyRevenue");
            double avgPayment = rs->getDouble("AvgPayment");

            std::cout << "   " << std::left << std::setw(8) << year
                << std::setw(12) << monthName
                << std::setw(12) << paymentCount
                << "$" << std::setw(17) << std::fixed << std::setprecision(2) << monthlyRevenue
                << "$" << std::setw(17) << std::fixed << std::setprecision(2) << avgPayment << "\n";

            totalTrendRevenue += monthlyRevenue;
            totalTrendPayments += paymentCount;
        }

        std::cout << "   " << std::string(70, '=') << "\n";
        std::cout << "   TREND SUMMARY: Total Revenue: $" << std::fixed << std::setprecision(2) << totalTrendRevenue;
        std::cout << " | Total Payments: " << totalTrendPayments << "\n";
        std::cout << "   " << std::string(70, '=') << "\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "\n   Error in revenue trends analysis: " << e.what() << "\n";
    }
}
void generateTextBasedCharts(sql::Connection* con) {
    std::cout << "\n\n";
    std::cout << "   ___________________________________________________________________\n";
    std::cout << "  |                                                                   |\n";
    std::cout << "  |                    VISUAL DATA REPRESENTATION                    |\n";
    std::cout << "  |                     (Performance Charts)                         |\n";
    std::cout << "  |___________________________________________________________________|\n\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        // Revenue distribution chart
        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                pr.Address,
                SUM(p.Amount) as Revenue
            FROM Payment p
            JOIN Contract c ON p.ContractID = c.ContractID
            JOIN property pr ON c.PropertyID = pr.PropertyID
            GROUP BY pr.PropertyID, pr.Address
            ORDER BY Revenue DESC
            LIMIT 8
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "   PROPERTY REVENUE DISTRIBUTION CHART:\n";
        std::cout << "   " << std::string(75, '=') << "\n";

        double maxRevenue = 0.0;
        std::vector<std::pair<std::string, double>> revenueData;

        // First pass: find max revenue and collect data
        while (rs->next()) {
            std::string address = rs->getString("Address");
            double revenue = rs->getDouble("Revenue");

            if (address.length() > 25) {
                address = address.substr(0, 22) + "...";
            }

            revenueData.push_back({ address, revenue });
            if (revenue > maxRevenue) maxRevenue = revenue;
        }

        // Generate bar chart with hash symbols
        for (const auto& data : revenueData) {
            std::string address = data.first;
            double revenue = data.second;
            int barLength = static_cast<int>((revenue / maxRevenue) * 35);

            std::cout << "   " << std::left << std::setw(27) << address
                << std::string(barLength, '#')
                << " $" << std::fixed << std::setprecision(0) << revenue << "\n";
        }
        std::cout << "   " << std::string(75, '=') << "\n";

        generatePaymentCategoryChart(con);

    }
    catch (const sql::SQLException& e) {
        std::cerr << "\n   Error in visual data representation: " << e.what() << "\n";
    }
}
void generateMonthlyRevenueAnalysis(sql::Connection* con) {
    std::cout << "\n\n   CURRENT YEAR MONTHLY BREAKDOWN:\n";
    std::cout << "   " << std::string(50, '-') << "\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                MONTHNAME(PaymentDate) as Month,
                COUNT(*) as Payments,
                SUM(Amount) as Revenue
            FROM Payment
            WHERE YEAR(PaymentDate) = YEAR(CURDATE())
            GROUP BY MONTH(PaymentDate), MONTHNAME(PaymentDate)
            ORDER BY MONTH(PaymentDate)
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "   " << std::left << std::setw(15) << "MONTH"
            << std::setw(12) << "PAYMENTS"
            << std::setw(18) << "REVENUE" << "\n";
        std::cout << "   " << std::string(50, '-') << "\n";

        double yearlyTotal = 0.0;
        int yearlyPayments = 0;

        while (rs->next()) {
            std::string month = rs->getString("Month");
            int payments = rs->getInt("Payments");
            double revenue = rs->getDouble("Revenue");

            std::cout << "   " << std::left << std::setw(15) << month
                << std::setw(12) << payments
                << "$" << std::setw(17) << std::fixed << std::setprecision(2) << revenue << "\n";

            yearlyTotal += revenue;
            yearlyPayments += payments;
        }

        std::cout << "   " << std::string(50, '=') << "\n";
        std::cout << "   " << std::left << std::setw(15) << "YEAR TOTAL"
            << std::setw(12) << yearlyPayments
            << "$" << std::setw(17) << std::fixed << std::setprecision(2) << yearlyTotal << "\n";
        std::cout << "   " << std::string(50, '=') << "\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "\n   Error in monthly revenue analysis: " << e.what() << "\n";
    }
}
void generatePaymentCategoryChart(sql::Connection* con) {
    std::cout << "\n\n   PAYMENT VALUE CATEGORY DISTRIBUTION:\n";
    std::cout << "   " << std::string(65, '=') << "\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                CASE 
                    WHEN Amount >= 2000 THEN 'High Value (2000+)'
                    WHEN Amount >= 1000 THEN 'Medium Value (1000-1999)'
                    WHEN Amount >= 500 THEN 'Standard (500-999)'
                    ELSE 'Low Value (Under 500)'
                END AS PaymentCategory,
                COUNT(*) as Count,
                SUM(Amount) as TotalAmount
            FROM Payment
            GROUP BY 
                CASE 
                    WHEN Amount >= 2000 THEN 'High Value (2000+)'
                    WHEN Amount >= 1000 THEN 'Medium Value (1000-1999)'
                    WHEN Amount >= 500 THEN 'Standard (500-999)'
                    ELSE 'Low Value (Under 500)'
                END
            ORDER BY TotalAmount DESC
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "   " << std::left << std::setw(25) << "CATEGORY"
            << std::setw(10) << "COUNT"
            << std::setw(18) << "TOTAL AMOUNT"
            << std::setw(12) << "PERCENTAGE" << "\n";
        std::cout << "   " << std::string(65, '-') << "\n";

        double grandTotal = 0.0;
        std::vector<std::tuple<std::string, int, double>> categoryData;

        // First pass to get grand total
        while (rs->next()) {
            std::string category = rs->getString("PaymentCategory");
            int count = rs->getInt("Count");
            double total = rs->getDouble("TotalAmount");

            categoryData.push_back(std::make_tuple(category, count, total));
            grandTotal += total;
        }

        // Second pass to display with percentages
        for (const auto& data : categoryData) {
            std::string category = std::get<0>(data);
            int count = std::get<1>(data);
            double total = std::get<2>(data);
            double percentage = (total / grandTotal) * 100;

            std::cout << "   " << std::left << std::setw(25) << category
                << std::setw(10) << count
                << "$" << std::setw(17) << std::fixed << std::setprecision(2) << total
                << std::setw(12) << std::fixed << std::setprecision(1) << percentage << "%" << "\n";
        }

        std::cout << "   " << std::string(65, '=') << "\n";
        std::cout << "   " << std::left << std::setw(35) << "TOTAL ACROSS ALL CATEGORIES"
            << "$" << std::setw(17) << std::fixed << std::setprecision(2) << grandTotal << "100.0%" << "\n";
        std::cout << "   " << std::string(65, '=') << "\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "\n   Error in payment category analysis: " << e.what() << "\n";
    }
}
//operational reportr
void operationalReports(sql::Connection* con) {
    if (!con) {
        std::cerr << "\n    ERROR: Database connection is null.\n";
        return;
    }

    try {
        // Beautiful header with gradient-like effect using different characters
        std::cout << "\n";
        std::cout << "    ╔══════════════════════════════════════════════════════════════════════════════╗\n";
        std::cout << "    ║                    COMPREHENSIVE OPERATIONAL ANALYSIS                        ║\n";
        std::cout << "    ║                           Business Intelligence Report                       ║\n";
        std::cout << "    ╚══════════════════════════════════════════════════════════════════════════════╝\n";
        std::cout << "\n";

        // Progress indicator style section headers
        std::cout << "    ┌─ SECTION 1 ─────────────────────────────────────────────────────────────── ─┐\n";
        std::cout << "    │  Contract Summary & Financial Metrics                                       │\n";
        std::cout << "    └─────────────────────────────────────────────────────────────────────────────┘\n";
        generateContractSummaryReport(con);

        std::cout << "\n    ┌─ SECTION 2 ────────────────────────────────────────────────────────────────┐\n";
        std::cout << "    │  Property Portfolio & Occupancy Analysis                                     │\n";
        std::cout << "    └──────────────────────────────────────────────────────────────────────────── ─┘\n";
        generatePropertyOccupancyAnalysis(con);

        std::cout << "\n    ┌─ SECTION 3 ────────────────────────────────────────────────────────────────┐\n";
        std::cout << "    │  Detailed Operations & Contract Intelligence                                │\n";
        std::cout << "    └─────────────────────────────────────────────────────────────────────────────┘\n";
        generateDetailedOperationalReport(con);

        std::cout << "\n    ┌─ SECTION 4 ────────────────────────────────────────────────────────────────┐\n";
        std::cout << "    │  Market Trends & Historical Analysis                                         │\n";
        std::cout << "    └────────────────────────────────────────────────────────────────────────── ───┘\n";
        generateContractTrendsReport(con);

        std::cout << "\n    ┌─ SECTION 5 ────────────────────────────────────────────────────────────────┐\n";
        std::cout << "    │  Visual Analytics & Performance Charts                                       │\n";
        std::cout << "    └──────────────────────────────────────────────────────────────────────────── ─┘\n";
        generateOperationalCharts(con);

        std::cout << "\n    ┌─ SECTION 6 ────────────────────────────────────────────────────────────────┐\n";
        std::cout << "    │  Risk Management & Renewal Pipeline                                          │\n";
        std::cout << "    └─────────────────────────────────────────────────────────────────────────── ──┘\n";
        generateLeaseExpirationReport(con);

        // Beautiful completion message
        std::cout << "\n";
        std::cout << "    ╔══════════════════════════════════════════════════════════════════════════════╗\n";
        std::cout << "    ║                        REPORT GENERATION COMPLETED                           ║\n";
        std::cout << "    ║                     All analytics have been processed                        ║\n";
        std::cout << "    ╚══════════════════════════════════════════════════════════════════════════════╝\n";
        std::cout << "\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "\n    ERROR [SQL]: " << e.what()
            << " (Code: " << e.getErrorCode() << ")\n";
    }
    catch (const std::exception& e) {
        std::cerr << "\n    ERROR [System]: " << e.what() << "\n";
    }
    catch (...) {
        std::cerr << "\n    ERROR [Unknown]: Unexpected system error occurred\n";
    }

    std::cout << "\n    Press ENTER to continue...";
    std::string enter;
    std::cin.ignore();
    std::getline(std::cin, enter);

    CLEAR_SCREEN();
}

void generateContractSummaryReport(sql::Connection* con) {
    std::cout << "\n    ─ ───────────────────────────────────────────────────────────────╮\n";
    std::cout << "      │                  CONTRACT SUMMARY METRICS                      │\n";
    std::cout << "                       Advanced Financial Analytics                    │\n";
    std::cout << "      ╰────────────────────────────────────────────────────────────────╯\n\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                COUNT(*) as TotalActiveContracts,
                COUNT(CASE WHEN IsActive = 0 THEN 1 END) as InactiveContracts,
                MAX(RentAmount) as HighestRent,
                MIN(RentAmount) as LowestRent,
                AVG(RentAmount) as AverageRent,
                SUM(RentAmount) as TotalMonthlyRevenue,
                AVG(DATEDIFF(EndDate, StartDate)) as AvgContractDuration
            FROM Contract
        )"));

        rs.reset(pstmt->executeQuery());

        if (rs->next()) {
            int totalActive = rs->getInt("TotalActiveContracts");
            int inactive = rs->getInt("InactiveContracts");
            double highestRent = rs->getDouble("HighestRent");
            double lowestRent = rs->getDouble("LowestRent");
            double averageRent = rs->getDouble("AverageRent");
            double totalRevenue = rs->getDouble("TotalMonthlyRevenue");
            double avgDuration = rs->getDouble("AvgContractDuration");

            // Create a beautiful metrics display
            std::cout << "        ┌─ PORTFOLIO OVERVIEW ─────────────────────────────────────────┐\n";
            std::cout << "        │                                                              │\n";
            std::cout << "        │  Active Contracts         " << std::setw(8) << totalActive << "                         │\n";
            std::cout << "        │  Inactive Contracts       " << std::setw(8) << inactive << "                         │\n";
            std::cout << "        │                                                              │\n";
            std::cout << "        └──────────────────────────────────────────────────────────────┘\n\n";

            std::cout << "        ┌─ REVENUE ANALYSIS ───────────────────────────────────────────┐\n";
            std::cout << "        │                                                              │\n";
            std::cout << "        │  Total Monthly Revenue    $" << std::setw(12) << std::fixed << std::setprecision(2) << totalRevenue << "                 │\n";
            std::cout << "        │  Average Contract Value   $" << std::setw(12) << std::fixed << std::setprecision(2) << averageRent << "                 │\n";
            std::cout << "        │  Highest Contract Value   $" << std::setw(12) << std::fixed << std::setprecision(2) << highestRent << "                 │\n";
            std::cout << "        │  Lowest Contract Value    $" << std::setw(12) << std::fixed << std::setprecision(2) << lowestRent << "                 │\n";
            std::cout << "        │                                                              │\n";
            std::cout << "        └──────────────────────────────────────────────────────────────┘\n\n";

            double occupancyRate = (static_cast<double>(totalActive) / (totalActive + inactive)) * 100;

            std::cout << "        ┌─ PERFORMANCE INDICATORS ─────────────────────────────────────┐\n";
            std::cout << "        │                                                              │\n";
            std::cout << "        │  Portfolio Occupancy Rate " << std::setw(6) << std::fixed << std::setprecision(1) << occupancyRate << "%                       │\n";
            std::cout << "        │  Average Contract Duration " << std::setw(5) << std::fixed << std::setprecision(0) << avgDuration << " days                   │\n";
            std::cout << "        │                                                              │\n";
            std::cout << "        └──────────────────────────────────────────────────────────────┘\n";
        }

    }
    catch (const sql::SQLException& e) {
        std::cerr << "        ERROR: Contract summary generation failed - " << e.what() << "\n";
    }
}

void generatePropertyOccupancyAnalysis(sql::Connection* con) {
    std::cout << "\n      ╭──────────────────────────────────────────────────────────────────╮\n";
    std::cout << "      │                 PROPERTY PORTFOLIO ANALYSIS                      │\n";
    std::cout << "      │               Real Estate Performance Metrics                   │\n";
    std::cout << "      ╰──────────────────────────────────────────────────────────────────╯\n\n";

    try {
        std::cout << "        ┌─ PROPERTY PERFORMANCE MATRIX ───────────────────────────────────────────────┐\n";
        std::cout << "        │                                                                              │\n";
        std::cout << "        │ " << std::left << std::setw(24) << "Property Location"
            << std::setw(12) << "Contracts"
            << std::setw(15) << "Monthly Revenue"
            << std::setw(13) << "Avg Duration"
            << std::setw(12) << "Status" << " │\n";
        std::cout << "        │ " << std::string(76, '─') << " │\n";

        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                pr.Address,
                COUNT(c.ContractID) as ContractCount,
                SUM(c.RentAmount) as TotalRent,
                AVG(DATEDIFF(c.EndDate, c.StartDate)) as AvgDuration,
                MAX(c.RentAmount) as MaxRent,
                MIN(c.RentAmount) as MinRent,
                SUM(CASE WHEN c.IsActive = 1 THEN 1 ELSE 0 END) as ActiveContracts
            FROM property pr
            LEFT JOIN Contract c ON pr.PropertyID = c.PropertyID
            GROUP BY pr.PropertyID, pr.Address
            ORDER BY TotalRent DESC
        )"));

        rs.reset(pstmt->executeQuery());
        double totalPropertyRevenue = 0.0;
        int totalActiveProperties = 0;

        while (rs->next()) {
            std::string address = rs->getString("Address");
            int contractCount = rs->getInt("ContractCount");
            double totalRent = rs->getDouble("TotalRent");
            double avgDuration = rs->getDouble("AvgDuration");
            int activeContracts = rs->getInt("ActiveContracts");

            if (address.length() > 22) {
                address = address.substr(0, 19) + "...";
            }

            std::string status = (activeContracts > 0) ? "OCCUPIED" : "VACANT";
            if (activeContracts > 0) totalActiveProperties++;

            std::cout << "        │ " << std::left << std::setw(24) << address
                << std::setw(12) << contractCount
                << "$" << std::setw(14) << std::fixed << std::setprecision(2) << totalRent
                << std::setw(13) << std::fixed << std::setprecision(0) << avgDuration
                << std::setw(12) << status << " │\n";

            totalPropertyRevenue += totalRent;
        }

        std::cout << "        │ " << std::string(76, '─') << " │\n";
        std::cout << "        │ " << std::left << std::setw(24) << "PORTFOLIO TOTAL:"
            << std::setw(12) << ""
            << "$" << std::setw(38) << std::fixed << std::setprecision(2) << totalPropertyRevenue << " │\n";
        std::cout << "        │                                                                              │\n";
        std::cout << "        └──────────────────────────────────────────────────────────────────────────────┘\n";

        std::cout << "\n        ┌─ PORTFOLIO SUMMARY ──────────────────────────────────────────┐\n";
        std::cout << "        │                                                              │\n";
        std::cout << "        │  Active Properties        " << std::setw(8) << totalActiveProperties << "                         │\n";
        std::cout << "        │  Total Portfolio Value    $" << std::setw(12) << std::fixed << std::setprecision(2) << totalPropertyRevenue << "                 │\n";
        std::cout << "        │                                                              │\n";
        std::cout << "        └──────────────────────────────────────────────────────────────┘\n";

        generateEmployeePerformanceAnalysis(con);

    }
    catch (const sql::SQLException& e) {
        std::cerr << "        ERROR: Property occupancy analysis failed - " << e.what() << "\n";
    }
}

void generateDetailedOperationalReport(sql::Connection* con) {
    std::cout << "\n      ╭──────────────────────────────────────────────────────────────────╮\n";
    std::cout << "      │                OPERATIONAL INTELLIGENCE REPORT                   │\n";
    std::cout << "      │              Contract Status & Risk Assessment                   │\n";
    std::cout << "      ╰──────────────────────────────────────────────────────────────────╯\n\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                c.ContractID,
                c.StartDate,
                c.EndDate,
                c.RentAmount,
                t.Name AS TenantName,
                pr.Address AS PropertyAddress,
                e.Name AS EmployeeName,
                DATEDIFF(c.EndDate, CURDATE()) as DaysToExpire,
                CASE 
                    WHEN c.RentAmount > (SELECT AVG(RentAmount) FROM Contract WHERE IsActive = 1) THEN 'Premium'
                    WHEN c.RentAmount = (SELECT AVG(RentAmount) FROM Contract WHERE IsActive = 1) THEN 'Standard'
                    ELSE 'Budget'
                END AS RentCategory,
                CASE 
                    WHEN DATEDIFF(c.EndDate, CURDATE()) <= 30 THEN 'URGENT'
                    WHEN DATEDIFF(c.EndDate, CURDATE()) <= 90 THEN 'SOON'
                    ELSE 'STABLE'
                END AS ExpirationStatus
            FROM Contract c
            JOIN tenant_new t ON c.TenantID = t.TenantID
            JOIN property pr ON c.PropertyID = pr.PropertyID
            JOIN employee e ON c.EmployeeID = e.EmployID
            WHERE c.IsActive = 1
            ORDER BY DaysToExpire ASC
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "        ┌─ ACTIVE CONTRACT REGISTRY ──────────────────────────────────────────────────────────────────────────────────────┐\n";
        std::cout << "        │                                                                                                                      │\n";
        std::cout << "        │ " << std::left << std::setw(8) << "ID"
            << std::setw(12) << "Start Date"
            << std::setw(12) << "End Date"
            << std::setw(10) << "Rent"
            << std::setw(16) << "Tenant"
            << std::setw(16) << "Property"
            << std::setw(12) << "Manager"
            << std::setw(8) << "Days"
            << std::setw(10) << "Category"
            << std::setw(8) << "Priority" << " │\n";
        std::cout << "        │ " << std::string(112, '─') << " │\n";

        int urgentCount = 0, soonCount = 0, stableCount = 0;

        while (rs->next()) {
            int contractID = rs->getInt("ContractID");
            std::string startDate = rs->getString("StartDate");
            std::string endDate = rs->getString("EndDate");
            double rentAmount = rs->getDouble("RentAmount");
            std::string tenant = rs->getString("TenantName");
            std::string property = rs->getString("PropertyAddress");
            std::string employee = rs->getString("EmployeeName");
            int daysToExpire = rs->getInt("DaysToExpire");
            std::string rentCategory = rs->getString("RentCategory");
            std::string expirationStatus = rs->getString("ExpirationStatus");

            if (tenant.length() > 13) tenant = tenant.substr(0, 10) + "...";
            if (property.length() > 13) property = property.substr(0, 10) + "...";
            if (employee.length() > 9) employee = employee.substr(0, 6) + "...";

            if (expirationStatus == "URGENT") urgentCount++;
            else if (expirationStatus == "SOON") soonCount++;
            else stableCount++;

            std::cout << "        │ " << std::left << std::setw(8) << contractID
                << std::setw(12) << startDate
                << std::setw(12) << endDate
                << "$" << std::setw(9) << std::fixed << std::setprecision(0) << rentAmount
                << std::setw(16) << tenant
                << std::setw(16) << property
                << std::setw(12) << employee
                << std::setw(8) << daysToExpire
                << std::setw(10) << rentCategory
                << std::setw(8) << expirationStatus << " │\n";
        }

        std::cout << "        │ " << std::string(112, '─') << " │\n";
        std::cout << "        │                                                                                                                      │\n";
        std::cout << "        └──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┘\n";

        std::cout << "\n        ┌─ RENEWAL PRIORITY ANALYSIS ──────────────────────────────────────┐\n";
        std::cout << "        │                                                              │\n";
        std::cout << "        │  URGENT Renewals (≤30 days)   " << std::setw(8) << urgentCount << " contracts                │\n";
        std::cout << "        │  SOON Renewals (31-90 days)   " << std::setw(8) << soonCount << " contracts                │\n";
        std::cout << "        │  STABLE Contracts (>90 days)  " << std::setw(8) << stableCount << " contracts                │\n";
        std::cout << "        │                                                              │\n";
        std::cout << "        └──────────────────────────────────────────────────────────────┘\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "        ERROR: Detailed operational report failed - " << e.what() << "\n";
    }
}

void generateContractTrendsReport(sql::Connection* con) {
    std::cout << "\n      ╭──────────────────────────────────────────────────────────────────╮\n";
    std::cout << "      │                   MARKET TRENDS ANALYSIS                         │\n";
    std::cout << "      │               Historical Performance Tracking                    │\n";
    std::cout << "      ╰──────────────────────────────────────────────────────────────────╯\n\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                YEAR(StartDate) as ContractYear,
                MONTH(StartDate) as ContractMonth,
                MONTHNAME(StartDate) as MonthName,
                COUNT(*) as NewContracts,
                AVG(RentAmount) as AvgRent,
                SUM(RentAmount) as TotalRentValue,
                AVG(DATEDIFF(EndDate, StartDate)) as AvgContractLength
            FROM Contract
            GROUP BY YEAR(StartDate), MONTH(StartDate), MONTHNAME(StartDate)
            ORDER BY ContractYear DESC, ContractMonth DESC
            LIMIT 12
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "        ┌─ MONTHLY PERFORMANCE TRENDS ─────────────────────────────────────────────────┐\n";
        std::cout << "        │                                                                               │\n";
        std::cout << "        │ " << std::left << std::setw(6) << "Year"
            << std::setw(12) << "Month"
            << std::setw(10) << "New"
            << std::setw(12) << "Avg Rent"
            << std::setw(15) << "Total Value"
            << std::setw(12) << "Avg Length" << " │\n";
        std::cout << "        │ " << std::string(67, '─') << " │\n";

        double totalTrendValue = 0.0;
        int totalNewContracts = 0;

        while (rs->next()) {
            int year = rs->getInt("ContractYear");
            std::string monthName = rs->getString("MonthName");
            int newContracts = rs->getInt("NewContracts");
            double avgRent = rs->getDouble("AvgRent");
            double totalRentValue = rs->getDouble("TotalRentValue");
            double avgLength = rs->getDouble("AvgContractLength");

            std::cout << "        │ " << std::left << std::setw(6) << year
                << std::setw(12) << monthName
                << std::setw(10) << newContracts
                << "$" << std::setw(11) << std::fixed << std::setprecision(0) << avgRent
                << "$" << std::setw(14) << std::fixed << std::setprecision(0) << totalRentValue
                << std::setw(12) << std::fixed << std::setprecision(0) << avgLength << " │\n";

            totalTrendValue += totalRentValue;
            totalNewContracts += newContracts;
        }

        std::cout << "        │ " << std::string(67, '─') << " │\n";
        std::cout << "        │                                                                               │\n";
        std::cout << "        └───────────────────────────────────────────────────────────────────────────────┘\n";

        std::cout << "\n        ┌─ TREND SUMMARY ──────────────────────────────────────────────┐\n";
        std::cout << "        │                                                              │\n";
        std::cout << "        │  Total Historical Value   $" << std::setw(12) << std::fixed << std::setprecision(0) << totalTrendValue << "                 │\n";
        std::cout << "        │  New Contracts Signed     " << std::setw(8) << totalNewContracts << "                         │\n";
        std::cout << "        │                                                              │\n";
        std::cout << "        └──────────────────────────────────────────────────────────────┘\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "        ERROR: Contract trends report failed - " << e.what() << "\n";
    }
}

void generateOperationalCharts(sql::Connection* con) {
    std::cout << "\n      ╭──────────────────────────────────────────────────────────────────╮\n";
    std::cout << "      │                    VISUAL ANALYTICS SUITE                       │\n";
    std::cout << "      │                Performance Data Visualization                   │\n";
    std::cout << "      ╰──────────────────────────────────────────────────────────────────╯\n\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                pr.Address,
                SUM(c.RentAmount) as TotalRent,
                COUNT(c.ContractID) as ContractCount
            FROM property pr
            LEFT JOIN Contract c ON pr.PropertyID = c.PropertyID AND c.IsActive = 1
            GROUP BY pr.PropertyID, pr.Address
            HAVING TotalRent > 0
            ORDER BY TotalRent DESC
            LIMIT 10
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "        ┌─ REVENUE DISTRIBUTION ANALYSIS ──────────────────────────────────────────────┐\n";
        std::cout << "        │                                                                               │\n";

        double maxRent = 0.0;
        std::vector<std::tuple<std::string, double, int>> rentData;

        while (rs->next()) {
            std::string address = rs->getString("Address");
            double totalRent = rs->getDouble("TotalRent");
            int contractCount = rs->getInt("ContractCount");

            if (address.length() > 20) {
                address = address.substr(0, 17) + "...";
            }

            rentData.push_back({ address, totalRent, contractCount });
            if (totalRent > maxRent) maxRent = totalRent;
        }

        for (const auto& data : rentData) {
            std::string address = std::get<0>(data);
            double totalRent = std::get<1>(data);
            int contractCount = std::get<2>(data);
            int barLength = static_cast<int>((totalRent / maxRent) * 30);

            std::cout << "        │ " << std::left << std::setw(22) << address
                << std::string(barLength, '#')
                << std::string(30 - barLength, ' ')
                << " $" << std::fixed << std::setprecision(0) << totalRent
                << " (" << contractCount << ") │\n";
        }

        std::cout << "        │                                                                               │\n";
        std::cout << "        └───────────────────────────────────────────────────────────────────────────────┘\n";

        generateContractStatusChart(con);

    }
    catch (const sql::SQLException& e) {
        std::cerr << "        ERROR: Operational charts generation failed - " << e.what() << "\n";
    }
}

void generateLeaseExpirationReport(sql::Connection* con) {
    std::cout << "\n      ╭──────────────────────────────────────────────────────────────────╮\n";
    std::cout << "      │                   RISK MANAGEMENT ANALYSIS                       │\n";
    std::cout << "      │                Lease Expiration & Renewal Pipeline              │\n";
    std::cout << "      ╰──────────────────────────────────────────────────────────────────╯\n\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                CASE 
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 0 THEN 'EXPIRED'
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 30 THEN 'Next 30 Days'
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 60 THEN '31-60 Days'
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 90 THEN '61-90 Days'
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 180 THEN '3-6 Months'
                    ELSE '6+ Months'
                END AS ExpirationWindow,
                COUNT(*) as ContractCount,
                SUM(RentAmount) as TotalRentAtRisk,
                AVG(RentAmount) as AvgRent
            FROM Contract
            WHERE IsActive = 1
            GROUP BY 
                CASE 
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 0 THEN 'EXPIRED'
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 30 THEN 'Next 30 Days'
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 60 THEN '31-60 Days'
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 90 THEN '61-90 Days'
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 180 THEN '3-6 Months'
                    ELSE '6+ Months'
                END
            ORDER BY 
                CASE 
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 0 THEN 1
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 30 THEN 2
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 60 THEN 3
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 90 THEN 4
                    WHEN DATEDIFF(EndDate, CURDATE()) <= 180 THEN 5
                    ELSE 6
                END
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "        ┌─ EXPIRATION TIMELINE ANALYSIS ───────────────────────────────────────────────┐\n";
        std::cout << "        │                                                                               │\n";
        std::cout << "        │ " << std::left << std::setw(15) << "Time Window"
            << std::setw(10) << "Contracts"
            << std::setw(15) << "Rent at Risk"
            << std::setw(12) << "Avg Rent"
            << std::setw(12) << "Priority" << " │\n";
        std::cout << "        │ " << std::string(64, '─') << " │\n";

        double totalRentAtRisk = 0.0;
        int highPriorityContracts = 0;

        while (rs->next()) {
            std::string window = rs->getString("ExpirationWindow");
            int contractCount = rs->getInt("ContractCount");
            double rentAtRisk = rs->getDouble("TotalRentAtRisk");
            double avgRent = rs->getDouble("AvgRent");

            std::string priority = "LOW";
            if (window == "EXPIRED" || window == "Next 30 Days") {
                priority = "HIGH";
                highPriorityContracts += contractCount;
            }
            else if (window == "31-60 Days" || window == "61-90 Days") {
                priority = "MEDIUM";
            }

            std::cout << "        │ " << std::left << std::setw(15) << window
                << std::setw(10) << contractCount
                << "$" << std::setw(14) << std::fixed << std::setprecision(0) << rentAtRisk
                << "$" << std::setw(11) << std::fixed << std::setprecision(0) << avgRent
                << std::setw(12) << priority << " │\n";

            totalRentAtRisk += rentAtRisk;
        }

        std::cout << "        │ " << std::string(64, '─') << " │\n";
        std::cout << "        │                                                                               │\n";
        std::cout << "        └───────────────────────────────────────────────────────────────────────────────┘\n";

        std::cout << "\n        ┌─ RISK ASSESSMENT SUMMARY ────────────────────────────────────┐\n";
        std::cout << "        │                                                              │\n";
        std::cout << "        │  HIGH PRIORITY RENEWALS    " << std::setw(8) << highPriorityContracts << " contracts                │\n";
        std::cout << "        │  TOTAL RENT AT RISK        $" << std::setw(12) << std::fixed << std::setprecision(0) << totalRentAtRisk << "/month          │\n";
        std::cout << "        │                                                              │\n";
        std::cout << "        └──────────────────────────────────────────────────────────────┘\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "        ERROR: Lease expiration report failed - " << e.what() << "\n";
    }
}

void generateEmployeePerformanceAnalysis(sql::Connection* con) {
    std::cout << "\n        ┌─ EMPLOYEE PERFORMANCE METRICS ───────────────────────────────────┐\n";
    std::cout << "        │                                                              │\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                e.Name as EmployeeName,
                COUNT(c.ContractID) as ManagedContracts,
                SUM(c.RentAmount) as TotalRentManaged,
                AVG(c.RentAmount) as AvgContractValue
            FROM employee e
            LEFT JOIN Contract c ON e.EmployID = c.EmployeeID AND c.IsActive = 1
            GROUP BY e.EmployID, e.Name
            HAVING ManagedContracts > 0
            ORDER BY TotalRentManaged DESC
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "        │ " << std::left << std::setw(18) << "Employee Name"
            << std::setw(12) << "Contracts"
            << std::setw(15) << "Total Revenue"
            << std::setw(12) << "Avg Value" << " │\n";
        std::cout << "        │ " << std::string(57, '─') << " │\n";

        while (rs->next()) {
            std::string name = rs->getString("EmployeeName");
            int contracts = rs->getInt("ManagedContracts");
            double totalRent = rs->getDouble("TotalRentManaged");
            double avgValue = rs->getDouble("AvgContractValue");

            if (name.length() > 15) name = name.substr(0, 12) + "...";

            std::cout << "        │ " << std::left << std::setw(18) << name
                << std::setw(12) << contracts
                << "$" << std::setw(14) << std::fixed << std::setprecision(0) << totalRent
                << "$" << std::setw(11) << std::fixed << std::setprecision(0) << avgValue << " │\n";
        }

        std::cout << "        │                                                              │\n";
        std::cout << "        └──────────────────────────────────────────────────────────────┘\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "        ERROR: Employee performance analysis failed - " << e.what() << "\n";
    }
}

void generateContractStatusChart(sql::Connection* con) {
    std::cout << "\n        ┌─ CONTRACT STATUS DISTRIBUTION ────────────────────────────────────┐\n";
    std::cout << "        │                                                               │\n";

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt;
        std::unique_ptr<sql::ResultSet> rs;

        pstmt.reset(con->prepareStatement(R"(
            SELECT 
                CASE 
                    WHEN IsActive = 1 AND DATEDIFF(EndDate, CURDATE()) > 90 THEN 'Active & Stable'
                    WHEN IsActive = 1 AND DATEDIFF(EndDate, CURDATE()) <= 90 THEN 'Active & Expiring Soon'
                    WHEN IsActive = 1 AND DATEDIFF(EndDate, CURDATE()) <= 0 THEN 'Active & Expired'
                    ELSE 'Inactive'
                END AS ContractStatus,
                COUNT(*) as Count,
                SUM(RentAmount) as TotalRent
            FROM Contract
            GROUP BY 
                CASE 
                    WHEN IsActive = 1 AND DATEDIFF(EndDate, CURDATE()) > 90 THEN 'Active & Stable'
                    WHEN IsActive = 1 AND DATEDIFF(EndDate, CURDATE()) <= 90 THEN 'Active & Expiring Soon'
                    WHEN IsActive = 1 AND DATEDIFF(EndDate, CURDATE()) <= 0 THEN 'Active & Expired'
                    ELSE 'Inactive'
                END
            ORDER BY TotalRent DESC
        )"));

        rs.reset(pstmt->executeQuery());

        std::cout << "        │ " << std::left << std::setw(22) << "Contract Status"
            << std::setw(8) << "Count"
            << std::setw(15) << "Total Revenue"
            << std::setw(12) << "Percentage" << " │\n";
        std::cout << "        │ " << std::string(57, '─') << " │\n";

        double grandTotal = 0.0;
        std::vector<std::tuple<std::string, int, double>> statusData;

        // First pass to calculate grand total
        while (rs->next()) {
            std::string status = rs->getString("ContractStatus");
            int count = rs->getInt("Count");
            double totalRent = rs->getDouble("TotalRent");

            statusData.push_back({ status, count, totalRent });
            grandTotal += totalRent;
        }

        // Second pass to display with percentages
        for (const auto& data : statusData) {
            std::string status = std::get<0>(data);
            int count = std::get<1>(data);
            double totalRent = std::get<2>(data);
            double percentage = (grandTotal > 0) ? (totalRent / grandTotal) * 100 : 0;

            std::cout << "        │ " << std::left << std::setw(22) << status
                << std::setw(8) << count
                << "$" << std::setw(14) << std::fixed << std::setprecision(0) << totalRent
                << std::setw(8) << std::fixed << std::setprecision(1) << percentage << "%" << " │\n";
        }

        std::cout << "        │                                                               │\n";
        std::cout << "        └───────────────────────────────────────────────────────────────┘\n";

    }
    catch (const sql::SQLException& e) {
        std::cerr << "        ERROR: Contract status chart generation failed - " << e.what() << "\n";
    }
}