#pragma once

#include "record_file.hpp"

#include <string>

class FinanceManager {
public:
    FinanceManager();

    void addSale(const std::string &isbn, long long quantity, __int128 total);
    void addImport(const std::string &isbn, long long quantity, long long total);

    bool show(long long count);
    void report();

private:
    struct FinanceRecord {
        int type = 0;
        char isbn[21]{};
        long long quantity = 0;
        __int128 total = 0;
    };

    RecordFile<FinanceRecord> finances_;
};
