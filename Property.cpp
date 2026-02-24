#include "Property.h"
#include <iostream>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <algorithm> // for transform function
#include <iomanip>
using namespace std;

Property::Property() {}

string Property::toLowerCase(const string& input) {
    try {
        string result = input;
        transform(result.begin(), result.end(), result.begin(), ::tolower);
        return result;
    }
    catch (const exception& e) {
        cerr << "❌ Error converting string to lowercase: " << e.what() << endl;
        return input; // Return original string if conversion fails
    }
}

bool Property::isValidPropertyType(const string& type) {
    try {
        return (type == "house" || type == "apartment" || type == "shoplook");
    }
    catch (const exception& e) {
        cerr << "❌ Error validating property type: " << e.what() << endl;
        return false;
    }
}

void Property::inputDetails() {
    try {
        cout << "Enter Property ID: ";
        cin >> propertyID;

        // Check for input failure
        if (cin.fail() || propertyID <= 0) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            throw invalid_argument("Invalid Property ID. Must be a positive number.");
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "Enter Address: ";
        getline(cin, address);

        // Validate address is not empty
        if (address.empty() || address.find_first_not_of(" \t\n\r") == string::npos) {
            throw invalid_argument("Address cannot be empty.");
        }

        do {
            cout << "Enter Type (House, Apartment, ShopLook): ";
            getline(cin, type);

            if (type.empty()) {
                cout << "❌ Type cannot be empty. Please enter either 'House', 'Apartment', or 'ShopLook'.\n";
                continue;
            }

            type = toLowerCase(type);
            if (!isValidPropertyType(type)) {
                cout << "❌ Invalid type. Please enter either 'House', 'Apartment', or 'ShopLook'.\n";
            }
        } while (!isValidPropertyType(type));

        cout << "Enter Rent Amount: ";
        cin >> rentAmount;

        // Check for input failure and validate rent amount
        if (cin.fail() || rentAmount < 0) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            throw invalid_argument("Invalid rent amount. Must be a non-negative number.");
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    catch (const invalid_argument& e) {
        cout << "❌ Input error: " << e.what() << endl;
        throw; // Re-throw to be handled by calling function
    }
    catch (const exception& e) {
        cout << "❌ Unexpected error during input: " << e.what() << endl;
        throw;
    }
}

void Property::addProperty(sql::Connection* con) {
    // Validate database connection
    if (!con) {
        cout << "❌ Error: Database connection is null." << endl;
        return;
    }

    try {
        // Test database connection
        if (con->isClosed()) {
            cout << "❌ Error: Database connection is closed." << endl;
            return;
        }
    }
    catch (const sql::SQLException& e) {
        cout << "❌ Database connection error: " << e.what() << endl;
        return;
    }

    try {
        inputDetails();

        // Check for duplicate Property ID
        sql::PreparedStatement* checkStmt = con->prepareStatement(
            "SELECT COUNT(*) as count FROM property WHERE PropertyID = ?");
        checkStmt->setInt(1, propertyID);
        sql::ResultSet* checkRes = checkStmt->executeQuery();

        if (checkRes->next() && checkRes->getInt("count") > 0) {
            delete checkRes;
            delete checkStmt;
            cout << "❌ Property with ID " << propertyID << " already exists." << endl;
            return;
        }

        delete checkRes;
        delete checkStmt;

        sql::PreparedStatement* pstmt = con->prepareStatement(
            "INSERT INTO property (PropertyID, Address, Type, RentAmount) VALUES (?, ?, ?, ?)");
        pstmt->setInt(1, propertyID);
        pstmt->setString(2, address);
        pstmt->setString(3, type);
        pstmt->setDouble(4, rentAmount);

        int rowsAffected = pstmt->executeUpdate();
        delete pstmt;

        if (rowsAffected > 0) {
            cout << "✅ Property added successfully!" << endl;
        }
        else {
            cout << "❌ Failed to add property. No rows were affected." << endl;
        }
    }
    catch (const invalid_argument& e) {
        cout << "❌ Input validation error: " << e.what() << endl;
    }
    catch (const sql::SQLException& e) {
        cout << "❌ Database error adding property: " << e.what() << endl;
    }
    catch (const exception& e) {
        cout << "❌ Unexpected error adding property: " << e.what() << endl;
    }
}

void Property::editProperty(sql::Connection* con) {
    // Validate database connection
    if (!con) {
        cout << "❌ Error: Database connection is null." << endl;
        return;
    }

    try {
        // Test database connection
        if (con->isClosed()) {
            cout << "❌ Error: Database connection is closed." << endl;
            return;
        }
    }
    catch (const sql::SQLException& e) {
        cout << "❌ Database connection error: " << e.what() << endl;
        return;
    }

    try {
        cout << "Enter Property ID to edit: ";
        cin >> propertyID;

        if (cin.fail() || propertyID <= 0) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "❌ Invalid Property ID. Must be a positive number." << endl;
            return;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // Check if property exists
        sql::PreparedStatement* checkStmt = con->prepareStatement(
            "SELECT COUNT(*) as count FROM property WHERE PropertyID = ?");
        checkStmt->setInt(1, propertyID);
        sql::ResultSet* checkRes = checkStmt->executeQuery();

        if (checkRes->next() && checkRes->getInt("count") == 0) {
            delete checkRes;
            delete checkStmt;
            cout << "❌ Property with ID " << propertyID << " does not exist." << endl;
            return;
        }

        delete checkRes;
        delete checkStmt;

        cout << "Enter new Address: ";
        getline(cin, address);

        if (address.empty() || address.find_first_not_of(" \t\n\r") == string::npos) {
            cout << "❌ Address cannot be empty." << endl;
            return;
        }

        do {
            cout << "Enter new Type (House, Apartment, ShopLook): ";
            getline(cin, type);

            if (type.empty()) {
                cout << "❌ Type cannot be empty. Please enter either 'House', 'Apartment', or 'ShopLook'.\n";
                continue;
            }

            type = toLowerCase(type);
            if (!isValidPropertyType(type)) {
                cout << "❌ Invalid type. Please enter either 'House', 'Apartment', or 'ShopLook'.\n";
            }
        } while (!isValidPropertyType(type));

        cout << "Enter new Rent Amount: ";
        cin >> rentAmount;

        if (cin.fail() || rentAmount < 0) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "❌ Invalid rent amount. Must be a non-negative number." << endl;
            return;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        sql::PreparedStatement* pstmt = con->prepareStatement(
            "UPDATE property SET Address=?, Type=?, RentAmount=? WHERE PropertyID=?");
        pstmt->setString(1, address);
        pstmt->setString(2, type);
        pstmt->setDouble(3, rentAmount);
        pstmt->setInt(4, propertyID);

        int rowsAffected = pstmt->executeUpdate();
        delete pstmt;

        if (rowsAffected > 0) {
            cout << "✅ Property updated successfully!" << endl;
        }
        else {
            cout << "❌ Failed to update property. No rows were affected." << endl;
        }
    }
    catch (const sql::SQLException& e) {
        cout << "❌ Database error updating property: " << e.what() << endl;
    }
    catch (const exception& e) {
        cout << "❌ Unexpected error updating property: " << e.what() << endl;
    }
}

void Property::deleteProperty(sql::Connection* con) {
    // Validate database connection
    if (!con) {
        cout << "❌ Error: Database connection is null." << endl;
        return;
    }

    try {
        // Test database connection
        if (con->isClosed()) {
            cout << "❌ Error: Database connection is closed." << endl;
            return;
        }
    }
    catch (const sql::SQLException& e) {
        cout << "❌ Database connection error: " << e.what() << endl;
        return;
    }

    try {
        cout << "Enter Property ID to delete: ";
        cin >> propertyID;

        if (cin.fail() || propertyID <= 0) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "❌ Invalid Property ID. Must be a positive number." << endl;
            return;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // Check if property exists
        sql::PreparedStatement* checkStmt = con->prepareStatement(
            "SELECT COUNT(*) as count FROM property WHERE PropertyID = ?");
        checkStmt->setInt(1, propertyID);
        sql::ResultSet* checkRes = checkStmt->executeQuery();

        if (checkRes->next() && checkRes->getInt("count") == 0) {
            delete checkRes;
            delete checkStmt;
            cout << "❌ Property with ID " << propertyID << " does not exist." << endl;
            return;
        }

        delete checkRes;
        delete checkStmt;

        // Check if property is referenced in contracts
        sql::PreparedStatement* refCheckStmt = con->prepareStatement(
            "SELECT COUNT(*) as count FROM contract WHERE PropertyID = ?");
        refCheckStmt->setInt(1, propertyID);
        sql::ResultSet* refCheckRes = refCheckStmt->executeQuery();

        if (refCheckRes->next() && refCheckRes->getInt("count") > 0) {
            delete refCheckRes;
            delete refCheckStmt;
            cout << "❌ Cannot delete property. It is referenced in existing contracts." << endl;
            return;
        }

        delete refCheckRes;
        delete refCheckStmt;

        sql::PreparedStatement* pstmt = con->prepareStatement(
            "DELETE FROM property WHERE PropertyID=?");
        pstmt->setInt(1, propertyID);

        int rowsAffected = pstmt->executeUpdate();
        delete pstmt;

        if (rowsAffected > 0) {
            cout << "✅ Property deleted successfully!" << endl;
        }
        else {
            cout << "❌ Failed to delete property. No rows were affected." << endl;
        }
    }
    catch (const sql::SQLException& e) {
        cout << "❌ Database error deleting property: " << e.what() << endl;
    }
    catch (const exception& e) {
        cout << "❌ Unexpected error deleting property: " << e.what() << endl;
    }
}

void Property::viewProperties(sql::Connection* con) {
    // Validate database connection
    if (!con) {
        cout << setw(40) << " " << "❌ Error: Database connection is null." << endl;
        return;
    }

    try {
        // Test database connection
        if (con->isClosed()) {
            cout << setw(40) << " " << "❌ Error: Database connection is closed." << endl;
            return;
        }
    }
    catch (const sql::SQLException& e) {
        cout << setw(40) << " " << "❌ Database connection error: " << e.what() << endl;
        return;
    }

    try {
        sql::PreparedStatement* pstmt = con->prepareStatement("SELECT * FROM property ORDER BY PropertyID");
        sql::ResultSet* res = pstmt->executeQuery();

        cout << "\n" << setw(40) << " " << "📋 All Properties:\n";
        cout << setw(30) << " " << "=================================================================\n";
        cout << setw(30) << " " << left << setw(8) << "ID"
            << setw(30) << "Address"
            << setw(15) << "Type"
            << setw(10) << "Rent" << endl;
        cout << setw(30) << " " << "-----------------------------------------------------------------\n";

        bool hasResults = false;
        while (res->next()) {
            hasResults = true;
            cout << setw(30) << " " << left << setw(8) << res->getInt("PropertyID")
                << setw(30) << res->getString("Address")
                << setw(15) << res->getString("Type")
                << "$" << fixed << setprecision(2) << res->getDouble("RentAmount") << endl;
        }

        if (!hasResults) {
            cout << setw(40) << " " << "📋 No properties found in the database." << endl;
        }

        cout << setw(30) << " " << "=================================================================\n";

        delete res;
        delete pstmt;
    }
    catch (const sql::SQLException& e) {
        cout << setw(40) << " " << "❌ Database error viewing properties: " << e.what() << endl;
    }
    catch (const exception& e) {
        cout << setw(40) << " " << "❌ Unexpected error viewing properties: " << e.what() << endl;
    }
}
void Property::searchProperty(sql::Connection* con) {
    // Validate database connection
    if (!con) {
        cout << "❌ Error: Database connection is null." << endl;
        return;
    }

    try {
        // Test database connection
        if (con->isClosed()) {
            cout << "❌ Error: Database connection is closed." << endl;
            return;
        }
    }
    catch (const sql::SQLException& e) {
        cout << "❌ Database connection error: " << e.what() << endl;
        return;
    }

    try {
        int searchOption;
        cout << "Search Property by:\n1. Property ID\n2. Type\n3. Address\nChoose an option (1-3): ";
        cin >> searchOption;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "❌ Invalid input. Please enter a number between 1 and 3." << endl;
            return;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        string searchValue;
        switch (searchOption) {
        case 1: {
            cout << "Enter Property ID to search: ";
            cin >> propertyID;

            if (cin.fail() || propertyID <= 0) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "❌ Invalid Property ID. Must be a positive number." << endl;
                return;
            }

            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            try {
                sql::PreparedStatement* pstmt = con->prepareStatement(
                    "SELECT * FROM property WHERE PropertyID=?");
                pstmt->setInt(1, propertyID);
                sql::ResultSet* res = pstmt->executeQuery();

                if (res->next()) {
                    cout << "✅ Property Found:\n";
                    cout << "===========================================\n";
                    cout << "ID: " << res->getInt("PropertyID")
                        << ", Address: " << res->getString("Address")
                        << ", Type: " << res->getString("Type")
                        << ", Rent: $" << fixed << setprecision(2) << res->getDouble("RentAmount") << endl;
                    cout << "===========================================\n";
                }
                else {
                    cout << "❌ No property found with ID " << propertyID << endl;
                }

                delete res;
                delete pstmt;
            }
            catch (const sql::SQLException& e) {
                cout << "❌ Database error searching property by ID: " << e.what() << endl;
            }
            break;
        }

        case 2: {
            cout << "Enter Property Type to search (House, Apartment, ShopLook): ";
            getline(cin, searchValue);

            if (searchValue.empty()) {
                cout << "❌ Property type cannot be empty." << endl;
                return;
            }

            searchValue = toLowerCase(searchValue);

            if (!isValidPropertyType(searchValue)) {
                cout << "❌ Invalid property type. Please enter 'House', 'Apartment', or 'ShopLook'." << endl;
                return;
            }

            try {
                sql::PreparedStatement* pstmt = con->prepareStatement(
                    "SELECT * FROM property WHERE Type=? ORDER BY PropertyID");
                pstmt->setString(1, searchValue);
                sql::ResultSet* res = pstmt->executeQuery();

                cout << "\n📋 Properties of type '" << searchValue << "':\n";
                cout << "===========================================\n";

                bool found = false;
                while (res->next()) {
                    cout << "ID: " << res->getInt("PropertyID")
                        << ", Address: " << res->getString("Address")
                        << ", Type: " << res->getString("Type")
                        << ", Rent: $" << fixed << setprecision(2) << res->getDouble("RentAmount") << endl;
                    found = true;
                }

                if (!found) {
                    cout << "❌ No properties found with Type '" << searchValue << "'" << endl;
                }

                cout << "===========================================\n";

                delete res;
                delete pstmt;
            }
            catch (const sql::SQLException& e) {
                cout << "❌ Database error searching property by Type: " << e.what() << endl;
            }
            break;
        }

        case 3: {
            cout << "Enter Property Address to search: ";
            getline(cin, searchValue);

            if (searchValue.empty() || searchValue.find_first_not_of(" \t\n\r") == string::npos) {
                cout << "❌ Address cannot be empty." << endl;
                return;
            }

            try {
                sql::PreparedStatement* pstmt = con->prepareStatement(
                    "SELECT * FROM property WHERE Address LIKE ? ORDER BY PropertyID");
                pstmt->setString(1, "%" + searchValue + "%");
                sql::ResultSet* res = pstmt->executeQuery();

                cout << "\n📋 Properties with address containing '" << searchValue << "':\n";
                cout << "===========================================\n";

                bool found = false;
                while (res->next()) {
                    cout << "ID: " << res->getInt("PropertyID")
                        << ", Address: " << res->getString("Address")
                        << ", Type: " << res->getString("Type")
                        << ", Rent: $" << fixed << setprecision(2) << res->getDouble("RentAmount") << endl;
                    found = true;
                }

                if (!found) {
                    cout << "❌ No properties found with Address containing '" << searchValue << "'" << endl;
                }

                cout << "===========================================\n";

                delete res;
                delete pstmt;
            }
            catch (const sql::SQLException& e) {
                cout << "❌ Database error searching property by Address: " << e.what() << endl;
            }
            break;
        }

        default:
            cout << "❌ Invalid option selected. Please choose 1, 2, or 3." << endl;
            break;
        }
    }
    catch (const exception& e) {
        cout << "❌ Unexpected error during property search: " << e.what() << endl;
    }
}