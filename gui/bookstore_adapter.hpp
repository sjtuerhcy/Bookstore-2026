
#pragma once

#include "bookstore.hpp"
#include <string>

// 封装后端命令的执行结果
struct CommandResult {
    bool success;
    std::string output;
    bool running;
};

// Bookstore 后端与 GUI 之间的适配器
class BookstoreAdapter {
public:
    BookstoreAdapter() = default;

    // 执行原有命令
    CommandResult execute(const std::string &command);

    // 登录
    CommandResult login(const std::string &userID,
                        const std::string &password);

    // 退出当前账户
    CommandResult logout();

    // 注册账户
    CommandResult registerUser(
        const std::string &userID,
        const std::string &password,
        const std::string &username
    );

    // 查询所有图书
    CommandResult showBooks();

private:
    Bookstore bookstore_;
};