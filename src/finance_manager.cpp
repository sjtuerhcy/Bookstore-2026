#include"finance_manager.hpp"
#include"validation.hpp"

#include<iostream>

FinanceManager::FinanceManager() : finances_("finances.dat") {}

void FinanceManager::addSale(const std::string &isbn, long long quantity, long long total) {
    FinanceRecord record;
    record.type = 0;
    setText(record.isbn, isbn);
    record.quantity = quantity;
    record.total = total;
    finances_.append(record);
}

void FinanceManager::addImport(const std::string &isbn, long long quantity, long long total) {
    FinanceRecord record;
    record.type = 1;
    setText(record.isbn, isbn);
    record.quantity = quantity;
    record.total = total;
    finances_.append(record);
}

bool FinanceManager::show(long long count) {
    long long records = finances_.count();
    if (count == 0) {
        std::cout << '\n';
        return true;
    }
    if (count > records) {
        return false;
    }
    if (count < 0) {
        count = records;
    }
    long long income = 0;
    long long expense = 0;
    for (long long id = records - count; id < records; id++) {
        FinanceRecord record = finances_.read(id);
        if (record.type == 0) {
            income += record.total;
        }
        else {
            expense += record.total;
        }
    }
    std::cout << "+ " << moneyText(income) << " - " << moneyText(expense) << '\n';
    return true;
}