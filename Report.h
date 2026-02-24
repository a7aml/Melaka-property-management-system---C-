#ifndef REPORT_H
#define REPORT_H

#include <cppconn/connection.h>
#include <string>

class Report {
private:
    sql::Connection* con;
public:
    Report(sql::Connection* connection);
    void showTotalProfits();
    void showAverageRent();
    void showLongestRentedProperty();
    void showCheapestProperty();
    void showMostExpensiveProperty();
    void showTotalActiveContracts();
    void showTotalEndedContracts();
    void showMostActiveTenant();
    void showPropertiesWithoutContract();
    void showHighestPayingTenant();
    void showActiveContractRatio();
    void showPaymentsPerEmployee();
    void showMonthlyIncome();
};

// Declare the helper functions
void printTableHeader();
void printTableRow(const std::string& name, const std::string& value);

// Report menu
void ReportMenu(sql::Connection* con);

#endif
