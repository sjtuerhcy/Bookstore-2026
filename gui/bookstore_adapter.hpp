#pragma once
#include "bookstore.hpp"
#include <string>
#include <vector>
#include <utility>
#include <cstddef>

struct CommandResult {
    bool success = false;
    std::string output;
    bool running = true;
};

class BookstoreAdapter {
public:
    CommandResult execute(const std::string &command);
    CommandResult login(const std::string &id, const std::string &password);
    CommandResult switchUser(const std::string &id, const std::string &password = "");
    CommandResult logout();
    CommandResult registerUser(const std::string &id, const std::string &password,
                               const std::string &name);
    CommandResult showBooks();
    CommandResult searchBooks(const std::string &field, const std::string &value);
    CommandResult buyBook(const std::string &isbn, int quantity);
    CommandResult selectBook(const std::string &isbn);
    CommandResult modifyBook(const std::vector<std::pair<std::string,std::string>> &fields);
    CommandResult importStock(int quantity, const std::string &cost);
    CommandResult changePassword(const std::string &id, const std::string &oldPassword,
                                 const std::string &newPassword, bool reset = false);
    CommandResult addUser(const std::string &id, const std::string &password,
                          const std::string &privilege, const std::string &name);
    CommandResult deleteUser(const std::string &id);
    CommandResult finance(const std::string &count = "");
    CommandResult financeReport();
    CommandResult employeeReport();
    CommandResult systemLog();
    int currentPrivilege() const;
    std::string currentUser() const;
    std::size_t sessionDepth() const;
    std::string selectedISBN() const;
private:
    Bookstore bookstore_;
    CommandResult invalid();
};
