#include "log_manager.hpp"
#include "validation.hpp"

#include <iostream>

LogManager::LogManager() : logs_("logs.dat") {}

void LogManager::add(const std::string &userID, int privilege, const std::string &operation) {
    LogRecord record;
    setText(record.userID, userID);
    record.privilege = privilege;
    setText(record.operation, operation);
    logs_.append(record);
}

void LogManager::show() {
    const long long records = logs_.count();
    for (long long id = 0; id < records; id++) {
        const LogRecord record = logs_.read(id);
        std::cout << record.userID << '\t' << record.privilege << '\t' << record.operation << '\n';
    }
}

void LogManager::reportEmployee() {
    const long long records = logs_.count();
    for (long long id = 0; id < records; id++) {
        const LogRecord record = logs_.read(id);
        std::cout << record.userID << '\t' << record.operation << '\n';
    }
}
