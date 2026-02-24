#include "Report.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <vector>
#include <map>

using namespace std;

Report::Report(sql::Connection* connection) : con(connection) {}

void printTableHeader() {
    cout << "---------------------------------------------------------------" << endl;
    cout << "| " << left << setw(30) << "Report Name" << " | " << setw(25) << "Value" << " |" << endl;
    cout << "---------------------------------------------------------------" << endl;
}

void printTableRow(const string& name, const string& value) {
    cout << "| " << left << setw(30) << name << " | " << setw(25) << value << " |" << endl;
}

void Report::showTotalProfits() {
    sql::PreparedStatement* pstmt = con->prepareStatement("SELECT SUM(Amount) AS TotalProfits FROM Payment");
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        string val = "$" + res->getString("TotalProfits");
        printTableRow("Total Profits", val);
    }
    delete res;
    delete pstmt;
}

void Report::showAverageRent() {
    sql::PreparedStatement* pstmt = con->prepareStatement("SELECT AVG(RentAmount) AS AvgRent FROM Contract");
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        string val = "$" + res->getString("AvgRent");
        printTableRow("Average Rent", val);
    }
    delete res;
    delete pstmt;
}

void Report::showLongestRentedProperty() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT PropertyID, DATEDIFF(EndDate, StartDate) AS RentalDays "
        "FROM Contract WHERE IsActive=1 ORDER BY RentalDays DESC LIMIT 1"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        string val = res->getString("PropertyID") + " (" + res->getString("RentalDays") + " days)";
        printTableRow("Longest Rented Property", val);
    }
    delete res;
    delete pstmt;
}

void Report::showCheapestProperty() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT PropertyID, RentAmount FROM Contract ORDER BY RentAmount ASC LIMIT 1"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        string val = res->getString("PropertyID") + " ($" + res->getString("RentAmount") + ")";
        printTableRow("Cheapest Property", val);
    }
    delete res;
    delete pstmt;
}

void Report::showMostExpensiveProperty() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT PropertyID, RentAmount FROM Contract ORDER BY RentAmount DESC LIMIT 1"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        string val = res->getString("PropertyID") + " ($" + res->getString("RentAmount") + ")";
        printTableRow("Most Expensive Property", val);
    }
    delete res;
    delete pstmt;
}

void Report::showTotalActiveContracts() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT COUNT(*) AS TotalActive FROM Contract WHERE IsActive = 1"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        printTableRow("Total Active Contracts", res->getString("TotalActive"));
    }
    delete res;
    delete pstmt;
}

void Report::showTotalEndedContracts() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT COUNT(*) AS TotalEnded FROM Contract WHERE IsActive = 0"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        printTableRow("Total Ended Contracts", res->getString("TotalEnded"));
    }
    delete res;
    delete pstmt;
}

void Report::showMostActiveTenant() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT TenantID, COUNT(*) AS RentCount FROM Contract GROUP BY TenantID ORDER BY RentCount DESC LIMIT 1"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        string val = res->getString("TenantID") + " (" + res->getString("RentCount") + " contracts)";
        printTableRow("Most Active Tenant", val);
    }
    delete res;
    delete pstmt;
}

void Report::showPropertiesWithoutContract() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT PropertyID FROM Property WHERE PropertyID NOT IN "
        "(SELECT PropertyID FROM Contract WHERE IsActive = 1)"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    string properties;
    while (res->next()) {
        properties += res->getString("PropertyID") + " ";
    }
    if (properties.empty()) properties = "None";
    printTableRow("Available Properties", properties);
    delete res;
    delete pstmt;
}

void Report::showPaymentsPerEmployee() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT EmployeeID, SUM(Amount) AS TotalPaid FROM Payment GROUP BY EmployeeID ORDER BY TotalPaid DESC"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    cout << "\nPayments per Employee:\n";
    cout << left << setw(15) << "EmployeeID" << setw(20) << "Total Paid" << endl;
    cout << "----------------------------------\n";
    while (res->next()) {
        cout << setw(15) << res->getString("EmployeeID")
            << "$" << setw(19) << res->getString("TotalPaid") << endl;
    }
    delete res;
    delete pstmt;
}

void Report::showMonthlyIncome() {
    // Group payments by month/year and sum amount
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT DATE_FORMAT(PaymentDate, '%Y-%m') AS Month, SUM(Amount) AS Total FROM Payment GROUP BY Month ORDER BY Month"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    cout << "\nMonthly Income Report:\n";
    cout << left << setw(15) << "Month" << setw(20) << "Total Income" << endl;
    cout << "----------------------------------\n";
    while (res->next()) {
        cout << setw(15) << res->getString("Month")
            << "$" << setw(19) << res->getString("Total") << endl;
    }
    delete res;
    delete pstmt;
}

void Report::showHighestPayingTenant() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT c.TenantID, SUM(p.Amount) AS TotalPaid "
        "FROM Payment p JOIN Contract c ON p.ContractID = c.ContractID "
        "GROUP BY c.TenantID ORDER BY TotalPaid DESC LIMIT 1"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        string val = res->getString("TenantID") + " ($" + res->getString("TotalPaid") + ")";
        printTableRow("Highest Paying Tenant", val);
    }
    delete res;
    delete pstmt;
}

void Report::showActiveContractRatio() {
    sql::PreparedStatement* pstmt = con->prepareStatement(
        "SELECT "
        "SUM(CASE WHEN IsActive=1 THEN 1 ELSE 0 END) AS ActiveCount, "
        "COUNT(*) AS TotalContracts "
        "FROM Contract"
    );
    sql::ResultSet* res = pstmt->executeQuery();
    if (res->next()) {
        int active = res->getInt("ActiveCount");
        int total = res->getInt("TotalContracts");
        double ratio = total > 0 ? (double)active / total * 100.0 : 0.0;
        stringstream ss;
        ss << fixed << setprecision(2) << ratio << "%";
        printTableRow("Active Contracts Ratio", ss.str());
    }
    delete res;
    delete pstmt;
}

