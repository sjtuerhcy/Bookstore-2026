
#include "bookstore_adapter.hpp"

#include <iostream>
#include <sstream>
#include <streambuf>

namespace {

// 捕获后端通过 cout 输出的信息
// 使用 RAII 保证原来的输出流能够自动恢复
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

// 检查参数是否为合法的单个命令参数
bool validToken(const std::string &value) {
    return !value.empty() &&
           value.find_first_of(" \t\r\n") == std::string::npos &&
           value.find('\0') == std::string::npos;
}

} // namespace


// 统一执行后端命令并捕获输出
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


// 登录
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