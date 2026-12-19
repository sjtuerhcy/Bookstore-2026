#pragma once

#include "record_file.hpp"

#include <string>

class LogManager {
public:
    LogManager();

    void add(const std::string &userID, int privilege, const std::string &operation);
    void reportEmployee();
    void show();

private:
    struct LogRecord {
        char userID[31]{};
        int privilege = 0;
        char operation[256]{};
    };

    RecordFile<LogRecord> logs_;
};
