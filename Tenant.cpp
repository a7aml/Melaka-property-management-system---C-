#include "Tenant.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <regex>
#include <limits>
#include <algorithm>
#include <cctype>

Tenant::Tenant() {}

// Enhanced email validation with stricter rules
bool Tenant::isValidEmail(const string& email) {
    if (email.empty() || email.length() > 150) {
        return false;
    }

    // Check for basic structure and common invalid patterns
    if (email.find("..") != string::npos ||
        email.front() == '.' || email.back() == '.' ||
        email.front() == '@' || email.back() == '@') {
        return false;
    }

    const regex pattern(R"(^[a-zA-Z0-9]([a-zA-Z0-9._-]*[a-zA-Z0-9])?@[a-zA-Z0-9]([a-zA-Z0-9.-]*[a-zA-Z0-9])?\.[a-zA-Z]{2,}$)");
    return regex_match(email, pattern);
}

// Enhanced phone validation - digits only with optional country code
bool Tenant::isValidPhone(const string& phone) {
    if (phone.empty()) {
        return false;
    }

    // Remove all non-digit characters except + at the beginning
    string cleanPhone = phone;
    bool hasCountryCode = !cleanPhone.empty() && cleanPhone[0] == '+';

    // Remove + if present
    if (hasCountryCode) {
        cleanPhone = cleanPhone.substr(1);
    }

    // Check if remaining characters are all digits
    if (!all_of(cleanPhone.begin(), cleanPhone.end(), ::isdigit)) {
        return false;
    }

    // Check length (7-15 digits, possibly with country code)
    size_t length = cleanPhone.length();
    return (length >= 7 && length <= 15);
}

// Enhanced name validation - only letters and spaces
bool Tenant::isValidName(const string& name) {
    if (name.empty() || name.length() > 100) {
        return false;
    }

    // Check if name contains only letters, spaces, hyphens, and apostrophes
    for (char c : name) {
        if (!isalpha(c) && c != ' ' && c != '-' && c != '\'') {
            return false;
        }
    }

    // Check that name doesn't start or end with space
    if (name.front() == ' ' || name.back() == ' ') {
        return false;
    }

    // Check for multiple consecutive spaces
    if (name.find("  ") != string::npos) {
        return false;
    }

    return true;
}

// Enhanced password strength validation
bool Tenant::isValidPassword(const string& password) {
    if (password.length() < 6 || password.length() > 255) {
        return false;
    }

    bool hasUpper = false, hasLower = false, hasDigit = false, hasSpecial = false;

    for (char c : password) {
        if (isupper(c)) hasUpper = true;
        else if (islower(c)) hasLower = true;
        else if (isdigit(c)) hasDigit = true;
        else if (ispunct(c)) hasSpecial = true;
    }

    // Require at least 3 out of 4 character types
    int typeCount = hasUpper + hasLower + hasDigit + hasSpecial;
    return typeCount >= 3;
}

// Enhanced input sanitization
string Tenant::getSafeInput(const string& prompt, bool isRequired, int maxLength) {
    string input;
    int attempts = 0;
    const int maxAttempts = 3;

    while (attempts < maxAttempts) {
        cout << prompt;

        if (!getline(cin, input)) {
            if (cin.eof()) {
                throw runtime_error("End of input reached");
            }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            throw runtime_error("Failed to read input from console");
        }

        // Trim whitespace
        input.erase(0, input.find_first_not_of(" \t\n\r"));
        input.erase(input.find_last_not_of(" \t\n\r") + 1);

        // Check for required field
        if (isRequired && input.empty()) {
            attempts++;
            if (attempts < maxAttempts) {
                cout << "❌ Input cannot be empty. Please try again ("
                    << (maxAttempts - attempts) << " attempts remaining).\n";
                continue;
            }
            else {
                throw invalid_argument("Input cannot be empty after " + to_string(maxAttempts) + " attempts");
            }
        }

        // Check length
        if (maxLength > 0 && static_cast<int>(input.length()) > maxLength) {
            attempts++;
            if (attempts < maxAttempts) {
                cout << "❌ Input exceeds maximum length of " << maxLength
                    << " characters. Please try again (" << (maxAttempts - attempts)
                    << " attempts remaining).\n";
                continue;
            }
            else {
                throw invalid_argument("Input exceeds maximum length after " + to_string(maxAttempts) + " attempts");
            }
        }

        // Check for potentially malicious input
        if (input.find_first_of("'\";<>&|`$(){}[]\\") != string::npos) {
            attempts++;
            if (attempts < maxAttempts) {
                cout << "❌ Input contains invalid characters. Please try again ("
                    << (maxAttempts - attempts) << " attempts remaining).\n";
                continue;
            }
            else {
                throw invalid_argument("Input contains invalid characters");
            }
        }

        return input;
    }

    throw invalid_argument("Maximum input attempts exceeded");
}

// Enhanced integer input with range validation
int Tenant::getSafeIntInput(const string& prompt, int minValue, int maxValue) {
    int value;
    int attempts = 0;
    const int maxAttempts = 3;

    while (attempts < maxAttempts) {
        cout << prompt;

        if (!(cin >> value)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            attempts++;
            if (attempts < maxAttempts) {
                cout << "❌ Invalid input. Please enter a valid number ("
                    << (maxAttempts - attempts) << " attempts remaining): ";
                continue;
            }
            else {
                throw invalid_argument("Invalid number input after " + to_string(maxAttempts) + " attempts");
            }
        }

        if (value < minValue || value > maxValue) {
            attempts++;
            if (attempts < maxAttempts) {
                cout << "❌ Number must be between " << minValue << " and " << maxValue
                    << ". Please try again (" << (maxAttempts - attempts)
                    << " attempts remaining): ";
                continue;
            }
            else {
                throw invalid_argument("Number out of valid range after " + to_string(maxAttempts) + " attempts");
            }
        }

        return value;
    }

    throw invalid_argument("Maximum input attempts exceeded");
}

void Tenant::addTenant(sql::Connection* con) {
    if (!con) {
        cerr << "❌ Database connection is null\n";
        return;
    }

    cout << "\n--- Add Tenant ---\n";
    sql::PreparedStatement* pstmt = nullptr;

    try {
        // Get and validate name
        name = getSafeInput("Enter Name (letters, spaces, hyphens only): ", true, 100);
        if (!isValidName(name)) {
            throw invalid_argument("Name must contain only letters, spaces, hyphens, and apostrophes");
        }

        // Get and validate email
        email = getSafeInput("Enter Email: ", true, 150);
        if (!isValidEmail(email)) {
            throw invalid_argument("Invalid email format. Please enter a valid email address");
        }

        // Get and validate password
        string password;
        int passwordAttempts = 0;
        const int maxPasswordAttempts = 3;

        while (passwordAttempts < maxPasswordAttempts) {
            password = getSafeInput("Enter Password (min 8 chars, mix of upper/lower/digits/symbols): ", true, 255);

            if (isValidPassword(password)) {
                break;
            }

            passwordAttempts++;
            if (passwordAttempts < maxPasswordAttempts) {
                cout << "❌ Password must be 6-255 characters with at least 3 of: uppercase, lowercase, digits, symbols. "
                    << "Attempts remaining: " << (maxPasswordAttempts - passwordAttempts) << "\n";
            }
            else {
                throw invalid_argument("Password does not meet security requirements after " +
                    to_string(maxPasswordAttempts) + " attempts");
            }
        }

        // Get and validate phone
        phone = getSafeInput("Enter Phone (digits only, optional + for country code): ", true, 20);
        if (!isValidPhone(phone)) {
            throw invalid_argument("Phone number must contain only digits (7-15 digits, optional + prefix)");
        }

        // Check if email already exists
        sql::PreparedStatement* checkStmt = con->prepareStatement(
            "SELECT COUNT(*) as count FROM tenant_new WHERE Email = ?");

        if (!checkStmt) {
            throw runtime_error("Failed to prepare email check statement");
        }

        checkStmt->setString(1, email);
        sql::ResultSet* checkRes = checkStmt->executeQuery();

        if (!checkRes) {
            delete checkStmt;
            throw runtime_error("Failed to execute email check query");
        }

        if (checkRes->next() && checkRes->getInt("count") > 0) {
            delete checkRes;
            delete checkStmt;
            throw runtime_error("Email already exists in the system");
        }

        delete checkRes;
        delete checkStmt;

        // Insert new tenant
        pstmt = con->prepareStatement(
            "INSERT INTO tenant_new (Name, Email, Phone, Password) VALUES (?, ?, ?, ?)");

        if (!pstmt) {
            throw runtime_error("Failed to prepare insert statement");
        }

        pstmt->setString(1, name);
        pstmt->setString(2, email);
        pstmt->setString(3, phone);
        pstmt->setString(4, password); // TODO: Hash password before storing

        int affectedRows = pstmt->executeUpdate();

        if (affectedRows == 0) {
            throw runtime_error("Failed to insert tenant - no rows affected");
        }

        cout << "✅ Tenant added successfully.\n";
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
        cerr << "❌ Unknown error occurred while adding tenant" << endl;
    }

    // Cleanup
    if (pstmt) {
        delete pstmt;
    }
}

void Tenant::editTenant(sql::Connection* con) {
    if (!con) {
        cerr << "❌ Database connection is null\n";
        return;
    }

    cout << "\n--- Edit Tenant ---\n";
    sql::PreparedStatement* pstmt = nullptr;

    try {
        int id = getSafeIntInput("Enter Tenant ID to edit (1-999999): ", 1, 999999);
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // Check if tenant exists and get current data
        sql::PreparedStatement* checkStmt = con->prepareStatement(
            "SELECT Name, Email, Phone FROM tenant_new WHERE TenantID = ?");

        if (!checkStmt) {
            throw runtime_error("Failed to prepare tenant check statement");
        }

        checkStmt->setInt(1, id);
        sql::ResultSet* checkRes = checkStmt->executeQuery();

        if (!checkRes) {
            delete checkStmt;
            throw runtime_error("Failed to execute tenant check query");
        }

        if (!checkRes->next()) {
            delete checkRes;
            delete checkStmt;
            throw runtime_error("Tenant with ID " + to_string(id) + " not found");
        }

        // Display current data
        cout << "\nCurrent tenant information:\n";
        cout << "Name: " << checkRes->getString("Name") << "\n";
        cout << "Email: " << checkRes->getString("Email") << "\n";
        cout << "Phone: " << checkRes->getString("Phone") << "\n\n";

        delete checkRes;
        delete checkStmt;

        // Get and validate new inputs
        name = getSafeInput("Enter New Name (letters, spaces, hyphens only): ", true, 100);
        if (!isValidName(name)) {
            throw invalid_argument("Name must contain only letters, spaces, hyphens, and apostrophes");
        }

        email = getSafeInput("Enter New Email: ", true, 150);
        if (!isValidEmail(email)) {
            throw invalid_argument("Invalid email format. Please enter a valid email address");
        }

        // Get and validate password
        string password;
        int passwordAttempts = 0;
        const int maxPasswordAttempts = 3;

        while (passwordAttempts < maxPasswordAttempts) {
            password = getSafeInput("Enter New Password (min 8 chars, mix of upper/lower/digits/symbols): ", true, 255);

            if (isValidPassword(password)) {
                break;
            }

            passwordAttempts++;
            if (passwordAttempts < maxPasswordAttempts) {
                cout << "❌ Password must be 6-255 characters with at least 3 of: uppercase, lowercase, digits, symbols. "
                    << "Attempts remaining: " << (maxPasswordAttempts - passwordAttempts) << "\n";
            }
            else {
                throw invalid_argument("Password does not meet security requirements after " +
                    to_string(maxPasswordAttempts) + " attempts");
            }
        }

        phone = getSafeInput("Enter New Phone (digits only, optional + for country code): ", true, 20);
        if (!isValidPhone(phone)) {
            throw invalid_argument("Phone number must contain only digits (7-15 digits, optional + prefix)");
        }

        // Check if email already exists for different tenant
        sql::PreparedStatement* emailCheckStmt = con->prepareStatement(
            "SELECT COUNT(*) as count FROM tenant_new WHERE Email = ? AND TenantID != ?");

        if (!emailCheckStmt) {
            throw runtime_error("Failed to prepare email check statement");
        }

        emailCheckStmt->setString(1, email);
        emailCheckStmt->setInt(2, id);
        sql::ResultSet* emailCheckRes = emailCheckStmt->executeQuery();

        if (!emailCheckRes) {
            delete emailCheckStmt;
            throw runtime_error("Failed to execute email check query");
        }

        if (emailCheckRes->next() && emailCheckRes->getInt("count") > 0) {
            delete emailCheckRes;
            delete emailCheckStmt;
            throw runtime_error("Email already exists for another tenant");
        }

        delete emailCheckRes;
        delete emailCheckStmt;

        // Update tenant
        pstmt = con->prepareStatement(
            "UPDATE tenant_new SET Name = ?, Email = ?, Phone = ?, Password = ? WHERE TenantID = ?");

        if (!pstmt) {
            throw runtime_error("Failed to prepare update statement");
        }

        pstmt->setString(1, name);
        pstmt->setString(2, email);
        pstmt->setString(3, phone);
        pstmt->setString(4, password); // TODO: Hash password before storing
        pstmt->setInt(5, id);

        int affected = pstmt->executeUpdate();

        if (affected > 0) {
            cout << "✅ Tenant updated successfully.\n";
        }
        else {
            throw runtime_error("Update failed - no rows affected");
        }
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
        cerr << "❌ Unknown error occurred while editing tenant" << endl;
    }

    // Cleanup
    if (pstmt) {
        delete pstmt;
    }
}

void Tenant::deleteTenant(sql::Connection* con) {
    if (!con) {
        cerr << "❌ Database connection is null\n";
        return;
    }

    cout << "\n--- Delete Tenant ---\n";
    sql::PreparedStatement* pstmt = nullptr;

    try {
        int id = getSafeIntInput("Enter Tenant ID to delete (1-999999): ", 1, 999999);

        // Check if tenant exists before deletion
        sql::PreparedStatement* checkStmt = con->prepareStatement(
            "SELECT Name, Email FROM tenant_new WHERE TenantID = ?");

        if (!checkStmt) {
            throw runtime_error("Failed to prepare tenant check statement");
        }

        checkStmt->setInt(1, id);
        sql::ResultSet* checkRes = checkStmt->executeQuery();

        if (!checkRes) {
            delete checkStmt;
            throw runtime_error("Failed to execute tenant check query");
        }

        if (!checkRes->next()) {
            delete checkRes;
            delete checkStmt;
            throw runtime_error("Tenant with ID " + to_string(id) + " not found");
        }

        string tenantName = checkRes->getString("Name");
        string tenantEmail = checkRes->getString("Email");
        delete checkRes;
        delete checkStmt;

        // Display tenant info and confirm deletion
        cout << "\nTenant to delete:\n";
        cout << "ID: " << id << "\n";
        cout << "Name: " << tenantName << "\n";
        cout << "Email: " << tenantEmail << "\n\n";

        char confirm;
        int confirmAttempts = 0;
        const int maxConfirmAttempts = 3;

        while (confirmAttempts < maxConfirmAttempts) {
            cout << "Are you sure you want to delete this tenant? Type 'Y' to confirm or 'N' to cancel: ";

            if (!(cin >> confirm)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                confirmAttempts++;
                cout << "❌ Invalid input. ";
                continue;
            }

            confirm = toupper(confirm);

            if (confirm == 'Y' || confirm == 'N') {
                break;
            }

            confirmAttempts++;
            if (confirmAttempts < maxConfirmAttempts) {
                cout << "❌ Please enter 'Y' for Yes or 'N' for No. "
                    << "Attempts remaining: " << (maxConfirmAttempts - confirmAttempts) << "\n";
            }
        }

        if (confirmAttempts >= maxConfirmAttempts) {
            throw invalid_argument("Too many invalid confirmation attempts");
        }

        if (confirm != 'Y') {
            cout << "❌ Deletion cancelled.\n";
            return;
        }

        // Delete tenant
        pstmt = con->prepareStatement("DELETE FROM tenant_new WHERE TenantID = ?");

        if (!pstmt) {
            throw runtime_error("Failed to prepare delete statement");
        }

        pstmt->setInt(1, id);
        int affected = pstmt->executeUpdate();

        if (affected > 0) {
            cout << "✅ Tenant '" << tenantName << "' deleted successfully.\n";
        }
        else {
            throw runtime_error("Deletion failed - no rows affected");
        }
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
        cerr << "❌ Unknown error occurred while deleting tenant" << endl;
    }

    // Cleanup
    if (pstmt) {
        delete pstmt;
    }
}

void Tenant::viewTenants(sql::Connection* con) {
    if (!con) {
        cerr << "❌ Database connection is null\n";
        return;
    }

    cout << "\n--- Tenant List ---\n";
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        pstmt = con->prepareStatement("SELECT TenantID, Name, Email, Phone FROM tenant_new ORDER BY TenantID");

        if (!pstmt) {
            throw runtime_error("Failed to prepare select statement");
        }

        res = pstmt->executeQuery();

        if (!res) {
            throw runtime_error("Failed to execute select query");
        }

        bool hasRecords = false;
        cout << "--------------------------------------------------------------------------------\n";
        cout << left << setw(5) << "ID" << setw(20) << "Name" << setw(30) << "Email" << setw(15) << "Phone" << "\n";
        cout << "--------------------------------------------------------------------------------\n";

        while (res->next()) {
            hasRecords = true;
            cout << left << setw(5) << res->getInt("TenantID")
                << setw(20) << res->getString("Name").substr(0, 19)
                << setw(30) << res->getString("Email").substr(0, 29)
                << setw(15) << res->getString("Phone") << "\n";
        }

        if (!hasRecords) {
            cout << "No tenants found in the system.\n";
        }

        cout << "--------------------------------------------------------------------------------\n";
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
        cerr << "❌ Unknown error occurred while viewing tenants" << endl;
    }

    // Cleanup
    if (res) {
        delete res;
    }
    if (pstmt) {
        delete pstmt;
    }
}

void Tenant::searchTenant(sql::Connection* con) {
    if (!con) {
        cerr << "❌ Database connection is null\n";
        return;
    }

    cout << "\n--- Search Tenant ---\n";
    cout << "Search by:\n1. ID\n2. Name\n3. Phone\nChoose option (1-3): ";

    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        int choice = getSafeIntInput("", 1, 3);
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (choice == 1) {
            int id = getSafeIntInput("Enter Tenant ID (1-999999): ", 1, 999999);
            pstmt = con->prepareStatement("SELECT TenantID, Name, Email, Phone FROM tenant_new WHERE TenantID = ?");

            if (!pstmt) {
                throw runtime_error("Failed to prepare ID search statement");
            }

            pstmt->setInt(1, id);
        }
        else if (choice == 2) {
            string searchName = getSafeInput("Enter Name to search: ", true, 100);
            if (!isValidName(searchName)) {
                throw invalid_argument("Search name must contain only letters, spaces, hyphens, and apostrophes");
            }

            pstmt = con->prepareStatement("SELECT TenantID, Name, Email, Phone FROM tenant_new WHERE Name LIKE ?");

            if (!pstmt) {
                throw runtime_error("Failed to prepare name search statement");
            }

            pstmt->setString(1, "%" + searchName + "%");
        }
        else if (choice == 3) {
            string searchPhone = getSafeInput("Enter Phone to search (digits only): ", true, 20);
            if (!isValidPhone(searchPhone)) {
                throw invalid_argument("Search phone must contain only digits (optional + prefix)");
            }

            pstmt = con->prepareStatement("SELECT TenantID, Name, Email, Phone FROM tenant_new WHERE Phone LIKE ?");

            if (!pstmt) {
                throw runtime_error("Failed to prepare phone search statement");
            }

            pstmt->setString(1, "%" + searchPhone + "%");
        }

        res = pstmt->executeQuery();

        if (!res) {
            throw runtime_error("Failed to execute search query");
        }

        bool found = false;
        cout << "\n--- Search Results ---\n";
        cout << "--------------------------------------------------------------------------------\n";
        cout << left << setw(5) << "ID" << setw(20) << "Name" << setw(30) << "Email" << setw(15) << "Phone" << "\n";
        cout << "--------------------------------------------------------------------------------\n";

        while (res->next()) {
            found = true;
            cout << left << setw(5) << res->getInt("TenantID")
                << setw(20) << res->getString("Name").substr(0, 19)
                << setw(30) << res->getString("Email").substr(0, 29)
                << setw(15) << res->getString("Phone") << "\n";
        }

        if (!found) {
            cout << "❌ No matching tenant found.\n";
        }
        else {
            cout << "--------------------------------------------------------------------------------\n";
        }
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
        cerr << "❌ Unknown error occurred while searching tenants" << endl;
    }

    // Cleanup
    if (res) {
        delete res;
    }
    if (pstmt) {
        delete pstmt;
    }
}