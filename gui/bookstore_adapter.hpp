
#pragma once

#include "bookstore.hpp"
#include <string>
#include <cstddef>

struct CommandResult {
    bool success;
    std::string output;
    bool running;
};

class BookstoreAdapter {
public:
    BookstoreAdapter() = default;

    CommandResult execute(
        const std::string &command
    );

    CommandResult login(
        const std::string &userID,
        const std::string &password
    );

    CommandResult logout();

    CommandResult registerUser(
        const std::string &userID,
        const std::string &password,
        const std::string &username
    );

    CommandResult showBooks();

    CommandResult searchBooks(
        const std::string &field,
        const std::string &value
    );

    CommandResult buyBook(
        const std::string &isbn,
        int quantity
    );

    // 账户切换
    CommandResult switchUser(
        const std::string &userID,
        const std::string &password = ""
    );

    // 获取真实后端会话状态
    int currentPrivilege() const;

    std::string currentUser() const;

    std::size_t sessionDepth() const;

    std::string selectedISBN() const;

private:
    Bookstore bookstore_;
};