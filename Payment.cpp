#include "Payment.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits>
#include <stdexcept>
#include <memory>
#include <ctime>  // Add at the top for date functions


// Constructors
Payment::Payment() : paymentID(0), paymentDate(""), amount(0.0f), contractID(0), employeeID(0) {}

Payment::Payment(int id, std::string date, float amt, int contractId, int empId)
    : paymentID(id), paymentDate(date), amount(amt), contractID(contractId), employeeID(empId) {}

// Getters
int Payment::getPaymentID() const { return paymentID; }
std::string Payment::getPaymentDate() const { return paymentDate; }
float Payment::getAmount() const { return amount; }
int Payment::getContractID() const { return contractID; }
int Payment::getEmployeeID() const { return employeeID; }

// Setters
void Payment::setPaymentDate(const std::string& date) { paymentDate = date; }
void Payment::setAmount(float amt) { amount = amt; }
void Payment::setContractID(int contractId) { contractID = contractId; }
void Payment::setEmployeeID(int empId) { employeeID = empId; }

// Helper function for safe input handling
namespace {
    bool getValidatedInput(const std::string& prompt, int& value, int minVal, int maxVal) {
        const int maxAttempts = 3;
        int attempts = 0;

        while (attempts < maxAttempts) {
            std::cout << prompt;

            if (std::cin >> value) {
                if (value >= minVal && value <= maxVal) {
                    return true;
                }
                std::cout << "❌ Value must be between " << minVal << " and " << maxVal << ".\n";
            }
            else {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "❌ Invalid input. Please enter a number.\n";
            }
            attempts++;
        }

        std::cout << "❌ Too many invalid attempts.\n";
        return false;
    }

    bool getValidatedAmount(const std::string& prompt, float& value, double expectedAmount) {
        const int maxAttempts = 3;
        int attempts = 0;

        while (attempts < maxAttempts) {
            std::cout << prompt;

            if (std::cin >> value) {
                if (std::abs(value - expectedAmount) < 0.01) { // Use epsilon for float comparison
                    return true;
                }
                std::cout << "❌ Amount must be exactly " << expectedAmount << ".\n";
            }
            else {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "❌ Invalid input. Please enter a number.\n";
            }
            attempts++;
        }

        std::cout << "❌ Too many invalid attempts.\n";
        return false;
    }

    bool isValidDate(int month, int day) {
        if (month < 1 || month > 12) return false;
        if (day < 1 || day > 31) return false;

        // Basic month-day validation
        const int daysInMonth[] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        return day <= daysInMonth[month - 1];
    }
}

// Create Payment

bool Payment::create(sql::Connection* con) {
    if (!con) {
        std::cerr << "❌ Database connection is null.\n";
        return false;
    }

    std::unique_ptr<sql::PreparedStatement> pstmt;
    std::unique_ptr<sql::ResultSet> rs;

    try {
        // Validate contract and get rent amount
        pstmt.reset(con->prepareStatement(
            "SELECT RentAmount FROM contract WHERE ContractID = ?"
        ));
        pstmt->setInt(1, contractID);
        rs.reset(pstmt->executeQuery());

        if (!rs->next()) {
            std::cerr << "❌ Contract ID " << contractID << " does not exist.\n";
            return false;
        }

        double contractRentAmount = rs->getDouble("RentAmount");
        if (contractRentAmount <= 0) {
            std::cerr << "❌ Invalid rent amount in contract.\n";
            return false;
        }

        rs.reset();
        pstmt.reset();

        // Get and validate amount
        float enteredAmount;
        if (!getValidatedAmount("Enter amount (" + std::to_string(contractRentAmount) + "): ",
            enteredAmount, contractRentAmount)) {
            return false;
        }
        amount = enteredAmount;

        // 🟢 Use current system date
        time_t now = time(0);
        tm localTime;
        localtime_s(&localTime, &now);

        std::ostringstream oss;
        oss << (1900 + localTime.tm_year) << "-"
            << std::setw(2) << std::setfill('0') << (localTime.tm_mon + 1) << "-"
            << std::setw(2) << std::setfill('0') << localTime.tm_mday;

        paymentDate = oss.str();


        // Validate employee exists
        pstmt.reset(con->prepareStatement(
            "SELECT COUNT(*) FROM employee WHERE EmployID = ?"
        ));
        pstmt->setInt(1, employeeID);
        rs.reset(pstmt->executeQuery());

        if (!rs->next() || rs->getInt(1) == 0) {
            std::cerr << "❌ Employee ID " << employeeID << " does not exist.\n";
            return false;
        }

        rs.reset();
        pstmt.reset();

        // Check for duplicate payment (same contract and date)
        pstmt.reset(con->prepareStatement(
            "SELECT COUNT(*) FROM Payment WHERE ContractID = ? AND PaymentDate = ?"
        ));
        pstmt->setInt(1, contractID);
        pstmt->setString(2, paymentDate);
        rs.reset(pstmt->executeQuery());

        if (rs->next() && rs->getInt(1) > 0) {
            std::cerr << "❌ Payment already exists for this contract on " << paymentDate << ".\n";
            return false;
        }

        rs.reset();
        pstmt.reset();

        // Insert payment with transaction
        con->setAutoCommit(false);

        try {
            pstmt.reset(con->prepareStatement(
                "INSERT INTO Payment (PaymentDate, Amount, ContractID, EmployeeID) VALUES (?, ?, ?, ?)"
            ));
            pstmt->setString(1, paymentDate);
            pstmt->setDouble(2, amount);
            pstmt->setInt(3, contractID);
            pstmt->setInt(4, employeeID);

            int rowsAffected = pstmt->executeUpdate();
            if (rowsAffected != 1) {
                throw std::runtime_error("Insert failed - no rows affected");
            }

            con->commit();
            con->setAutoCommit(true);

            std::cout << "✅ Payment created successfully on " << paymentDate << ".\n";
            return true;
        }
        catch (...) {
            con->rollback();
            con->setAutoCommit(true);
            throw;
        }

    }
    catch (const sql::SQLException& e) {
        std::cerr << "❌ Database error in create(): " << e.what()
            << " (Error code: " << e.getErrorCode() << ")\n";
        return false;
    }
    catch (const std::exception& e) {
        std::cerr << "❌ Error in create(): " << e.what() << "\n";
        return false;
    }
    catch (...) {
        std::cerr << "❌ Unknown error in create()\n";
        return false;
    }
}
// Get all payments
std::vector<Payment> Payment::getAll(sql::Connection* con) {
    std::vector<Payment> payments;

    if (!con) {
        std::cerr << "❌ Database connection is null.\n";
        return payments;
    }

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(
            con->prepareStatement("SELECT * FROM Payment ORDER BY PaymentDate DESC")
        );
        std::unique_ptr<sql::ResultSet> rs(pstmt->executeQuery());

        while (rs->next()) {
            try {
                payments.emplace_back(
                    rs->getInt("PaymentID"),
                    rs->getString("PaymentDate"),
                    static_cast<float>(rs->getDouble("Amount")),
                    rs->getInt("ContractID"),
                    rs->getInt("EmployeeID")
                );
            }
            catch (const sql::SQLException& e) {
                std::cerr << "❌ Error reading payment record: " << e.what() << "\n";
                continue; // Skip this record and continue
            }
        }

    }
    catch (const sql::SQLException& e) {
        std::cerr << "❌ Database error in getAll(): " << e.what()
            << " (Error code: " << e.getErrorCode() << ")\n";
    }
    catch (const std::exception& e) {
        std::cerr << "❌ Error in getAll(): " << e.what() << "\n";
    }
    catch (...) {
        std::cerr << "❌ Unknown error in getAll()\n";
    }

    if (payments.empty()) {
        std::cout << "⚠️ No payments found.\n";
    }

    return payments;
}

// Get payments by contract ID
std::vector<Payment> Payment::getByContractID(sql::Connection* con, int contractId) {
    std::vector<Payment> payments;

    if (!con) {
        std::cerr << "❌ Database connection is null.\n";
        return payments;
    }

    if (contractId <= 0) {
        std::cerr << "❌ Invalid contract ID: " << contractId << "\n";
        return payments;
    }

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(
            con->prepareStatement("SELECT * FROM Payment WHERE ContractID = ? ORDER BY PaymentDate DESC")
        );
        pstmt->setInt(1, contractId);
        std::unique_ptr<sql::ResultSet> rs(pstmt->executeQuery());

        while (rs->next()) {
            try {
                payments.emplace_back(
                    rs->getInt("PaymentID"),
                    rs->getString("PaymentDate"),
                    static_cast<float>(rs->getDouble("Amount")),
                    rs->getInt("ContractID"),
                    rs->getInt("EmployeeID")
                );
            }
            catch (const sql::SQLException& e) {
                std::cerr << "❌ Error reading payment record: " << e.what() << "\n";
                continue; // Skip this record and continue
            }
        }

    }
    catch (const sql::SQLException& e) {
        std::cerr << "❌ Database error in getByContractID(): " << e.what()
            << " (Error code: " << e.getErrorCode() << ")\n";
    }
    catch (const std::exception& e) {
        std::cerr << "❌ Error in getByContractID(): " << e.what() << "\n";
    }
    catch (...) {
        std::cerr << "❌ Unknown error in getByContractID()\n";
    }

    if (payments.empty()) {
        std::cout << "⚠️ No payments found for contract ID " << contractId << ".\n";
    }

    return payments;
}

// Update payment
bool Payment::update(sql::Connection* con) {
    if (!con) {
        std::cerr << "❌ Database connection is null.\n";
        return false;
    }

    if (paymentID <= 0) {
        std::cerr << "❌ Invalid payment ID: " << paymentID << "\n";
        return false;
    }

    std::unique_ptr<sql::PreparedStatement> pstmt;
    std::unique_ptr<sql::ResultSet> rs;

    try {
        // Check if payment exists
        pstmt.reset(con->prepareStatement("SELECT COUNT(*) FROM Payment WHERE PaymentID = ?"));
        pstmt->setInt(1, paymentID);
        rs.reset(pstmt->executeQuery());

        if (!rs->next() || rs->getInt(1) == 0) {
            std::cerr << "❌ Payment ID " << paymentID << " does not exist.\n";
            return false;
        }

        rs.reset();
        pstmt.reset();

        // Validate contract and get rent amount
        pstmt.reset(con->prepareStatement(
            "SELECT RentAmount FROM contract WHERE ContractID = ?"
        ));
        pstmt->setInt(1, contractID);
        rs.reset(pstmt->executeQuery());

        if (!rs->next()) {
            std::cerr << "❌ Contract ID " << contractID << " does not exist.\n";
            return false;
        }

        double contractRentAmount = rs->getDouble("RentAmount");
        if (contractRentAmount <= 0) {
            std::cerr << "❌ Invalid rent amount in contract.\n";
            return false;
        }

        rs.reset();
        pstmt.reset();

        // Get and validate new amount
        float enteredAmount;
        if (!getValidatedAmount("Enter new rent amount (" + std::to_string(contractRentAmount) + "): ",
            enteredAmount, contractRentAmount)) {
            return false;
        }
        amount = enteredAmount;

        // Set current date as payment date
        time_t now = time(0);
        tm localTime;
        localtime_s(&localTime, &now);

        std::ostringstream oss;
        oss << (1900 + localTime.tm_year) << "-"
            << std::setw(2) << std::setfill('0') << (localTime.tm_mon + 1) << "-"
            << std::setw(2) << std::setfill('0') << localTime.tm_mday;

        paymentDate = oss.str();

        // Check for duplicate payment (different payment ID, same contract and date)
        pstmt.reset(con->prepareStatement(
            "SELECT COUNT(*) FROM Payment WHERE ContractID = ? AND PaymentDate = ? AND PaymentID != ?"
        ));
        pstmt->setInt(1, contractID);
        pstmt->setString(2, paymentDate);
        pstmt->setInt(3, paymentID);
        rs.reset(pstmt->executeQuery());

        if (rs->next() && rs->getInt(1) > 0) {
            std::cerr << "❌ Another payment already exists for this contract on " << paymentDate << ".\n";
            return false;
        }

        rs.reset();
        pstmt.reset();

        // Update with transaction
        con->setAutoCommit(false);

        try {
            pstmt.reset(con->prepareStatement(
                "UPDATE Payment SET PaymentDate = ?, Amount = ?, ContractID = ?, EmployeeID = ? WHERE PaymentID = ?"
            ));
            pstmt->setString(1, paymentDate);
            pstmt->setDouble(2, amount);
            pstmt->setInt(3, contractID);
            pstmt->setInt(4, employeeID);
            pstmt->setInt(5, paymentID);

            int rowsAffected = pstmt->executeUpdate();
            if (rowsAffected != 1) {
                throw std::runtime_error("Update failed - no rows affected");
            }

            con->commit();
            con->setAutoCommit(true);

            std::cout << "✅ Payment updated successfully.\n";
            return true;

        }
        catch (...) {
            con->rollback();
            con->setAutoCommit(true);
            throw;
        }

    }
    catch (const sql::SQLException& e) {
        std::cerr << "❌ Database error in update(): " << e.what()
            << " (Error code: " << e.getErrorCode() << ")\n";
        return false;
    }
    catch (const std::exception& e) {
        std::cerr << "❌ Error in update(): " << e.what() << "\n";
        return false;
    }
    catch (...) {
        std::cerr << "❌ Unknown error in update()\n";
        return false;
    }
}

// Delete payment
bool Payment::remove(sql::Connection* con) {
    if (!con) {
        std::cerr << "❌ Database connection is null.\n";
        return false;
    }

    if (paymentID <= 0) {
        std::cerr << "❌ Invalid payment ID: " << paymentID << "\n";
        return false;
    }

    try {
        // Check if payment exists
        std::unique_ptr<sql::PreparedStatement> checkStmt(
            con->prepareStatement("SELECT COUNT(*) FROM Payment WHERE PaymentID = ?")
        );
        checkStmt->setInt(1, paymentID);
        std::unique_ptr<sql::ResultSet> rs(checkStmt->executeQuery());

        if (!rs->next() || rs->getInt(1) == 0) {
            std::cerr << "❌ Payment ID " << paymentID << " does not exist.\n";
            return false;
        }

        // Delete with transaction
        con->setAutoCommit(false);

        try {
            std::unique_ptr<sql::PreparedStatement> pstmt(
                con->prepareStatement("DELETE FROM Payment WHERE PaymentID = ?")
            );
            pstmt->setInt(1, paymentID);

            int rowsAffected = pstmt->executeUpdate();
            if (rowsAffected != 1) {
                throw std::runtime_error("Delete failed - no rows affected");
            }

            con->commit();
            con->setAutoCommit(true);

            std::cout << "✅ Payment deleted successfully.\n";
            return true;

        }
        catch (...) {
            con->rollback();
            con->setAutoCommit(true);
            throw;
        }

    }
    catch (const sql::SQLException& e) {
        std::cerr << "❌ Database error in remove(): " << e.what()
            << " (Error code: " << e.getErrorCode() << ")\n";
        return false;
    }
    catch (const std::exception& e) {
        std::cerr << "❌ Error in remove(): " << e.what() << "\n";
        return false;
    }
    catch (...) {
        std::cerr << "❌ Unknown error in remove()\n";
        return false;
    }
}