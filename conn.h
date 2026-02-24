#pragma once
#include<iostream>
#include <cppconn/prepared_statement.h>
#include <algorithm>
#include<cstring>
#include<ctime>
#include <iomanip>
#include <cstdlib>
#include "mysql_connection.h"
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#ifdef _WIN32
#define CLEAR_SCREEN() system("cls")
#else
#define CLEAR_SCREEN() system("clear")
#endif
#ifndef DB_CONNECTION_H
#define DB_CONNECTION_H
#endif
using namespace std;
sql::Connection* checkdatabase();

sql::Connection* checkdatabase() {
    const string server = "tcp://localhost:3306";
    const string username = "root";
    const string password = "";
    const string dbname = "property_management";

    sql::Driver* driver;
    sql::Connection* con = nullptr;

    CLEAR_SCREEN();

    try {
        driver = get_driver_instance();
        con = driver->connect(server, username, password);
        con->setSchema(dbname);
    }
    catch (sql::SQLException& e) {
        cerr << "❌ Connection failed: " << e.what() << endl;
        exit(1);
    }

    return con;
}