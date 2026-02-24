#ifndef PAYMENT_H
#define PAYMENT_H

#include <string>
#include <vector>
#include <cppconn/connection.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>

class Payment {
private:
    int paymentID;
    std::string paymentDate;
    float amount;
    int contractID;
    int employeeID;

public:
    // Constructors
    Payment();
    Payment(int id, std::string date, float amt, int contractId, int empId);

    // Getters
    int getPaymentID() const;
    std::string getPaymentDate() const;
    float getAmount() const;
    int getContractID() const;
    int getEmployeeID() const;

    // Setters
    void setPaymentDate(const std::string& date);
    void setAmount(float amt);
    void setContractID(int contractId);
    void setEmployeeID(int empId);

    // CRUD operations
    bool create(sql::Connection* con);
    static std::vector<Payment> getAll(sql::Connection* con);
    static std::vector<Payment> getByContractID(sql::Connection* con, int contractId);
    bool update(sql::Connection* con);
    bool remove(sql::Connection* con);
};

#endif // PAYMENT_H
