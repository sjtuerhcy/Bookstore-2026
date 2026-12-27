
#include "bookstore_adapter.hpp"

#include <iostream>
#include <sstream>
#include <streambuf>

namespace {

// 捕获后端输出
class OutputCapture {
public:
    explicit OutputCapture(std::ostream &stream)
        : stream_(stream),
          oldBuffer_(stream.rdbuf(buffer_.rdbuf())) {
    }

    ~OutputCapture() {
        stream_.rdbuf(oldBuffer_);
    }

    OutputCapture(const OutputCapture &) = delete;
    OutputCapture &operator=(const OutputCapture &) = delete;

    std::string str() const {
        return buffer_.str();
    }

private:
    std::ostream &stream_;
    std::ostringstream buffer_;
    std::streambuf *oldBuffer_;
};

// 检查命令参数是否合法
bool validToken(const std::string &value) {
    return !value.empty() &&
           value.find_first_of(" \t\r\n") == std::string::npos &&
           value.find('\0') == std::string::npos;
}

} // namespace


// 执行后端命令
CommandResult BookstoreAdapter::execute(
    const std::string &command
) {
    OutputCapture capture(std::cout);

    bool success = bookstore_.execute(command);

    return {
        success,
        capture.str(),
        bookstore_.running()
    };
}


// 登录账户
CommandResult BookstoreAdapter::login(
    const std::string &userID,
    const std::string &password
) {
    if (!validToken(userID) || !validToken(password)) {
        return {false, "", bookstore_.running()};
    }

    return execute("su " + userID + " " + password);
}


// 退出当前账户
CommandResult BookstoreAdapter::logout() {
    return execute("logout");
}


// 注册用户
CommandResult BookstoreAdapter::registerUser(
    const std::string &userID,
    const std::string &password,
    const std::string &username
) {
    if (!validToken(userID) ||
        !validToken(password) ||
        !validToken(username)) {
        return {false, "", bookstore_.running()};
    }

    return execute(
        "register " + userID + " " +
        password + " " + username
    );
}


// 查询全部图书
CommandResult BookstoreAdapter::showBooks() {
    return execute("show");
}


// 切换账户
CommandResult BookstoreAdapter::switchUser(
    const std::string &userID,
    const std::string &password
) {
    if (!validToken(userID)) {
        return {false, "", bookstore_.running()};
    }

    // 尝试免密切换
    if (password.empty()) {
        return execute("su " + userID);
    }

    if (!validToken(password)) {
        return {false, "", bookstore_.running()};
    }

    return execute(
        "su " + userID + " " + password
    );
}


// 查询当前账户权限
int BookstoreAdapter::currentPrivilege() const {
    return bookstore_.getCurrentPrivilege();
}


// 查询当前用户 ID
std::string BookstoreAdapter::currentUser() const {
    return bookstore_.getCurrentUser();
}


// 查询登录栈深度
std::size_t BookstoreAdapter::sessionDepth() const {
    return bookstore_.getSessionDepth();
}


// 查询当前选中的图书 ISBN
std::string BookstoreAdapter::selectedISBN() const {
    return bookstore_.getSelectedISBN();
}

CommandResult BookstoreAdapter::searchBooks(
    const std::string &field,
    const std::string &value
) {
    if (!validToken(value) ||
        value.find('"') != std::string::npos) {
        return {false, "", bookstore_.running()};
    }

    if (field == "ISBN") {
        return execute("show -ISBN=" + value);
    }

    if (field == "name" ||
        field == "author" ||
        field == "keyword") {
        return execute(
            "show -" + field + "=\"" + value + "\""
        );
    }

    return {false, "", bookstore_.running()};
}

CommandResult BookstoreAdapter::buyBook(
    const std::string &isbn,
    int quantity
) {
    if (!validToken(isbn) || quantity <= 0) {
        return {false, "", bookstore_.running()};
    }

    return execute(
        "buy " + isbn + " " +
        std::to_string(quantity)
    );
}