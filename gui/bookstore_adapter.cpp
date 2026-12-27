#include "bookstore_adapter.hpp"
#include "validation.hpp"
#include <iostream>
#include <sstream>
#include <streambuf>
#include <set>

namespace {
class OutputCapture {
public:
    explicit OutputCapture(std::ostream &s)
        : stream_(s), previous_(s.rdbuf(buffer_.rdbuf())) {}
    ~OutputCapture() { stream_.rdbuf(previous_); }
    OutputCapture(const OutputCapture &) = delete;
    OutputCapture &operator=(const OutputCapture &) = delete;
    std::string str() const { return buffer_.str(); }
private:
    std::ostream &stream_;
    std::ostringstream buffer_;
    std::streambuf *previous_;
};

// Reuse the core validators; check that the existing parser keeps each field intact.
bool fieldToken(const std::string &key, const std::string &value,
                bool modify, std::string &token) {
    if (key == "ISBN") {
        if (!isISBN(value)) return false;
        token = "-ISBN=" + value;
    } else if (key == "price" && modify) {
        long long cents = 0;
        if (!isPrice(value, cents)) return false;
        token = "-price=" + value;
    } else if (key == "name" || key == "author" || key == "keyword") {
        if (value.find('"') != std::string::npos ||
            value.find_first_of("\r\n\t") != std::string::npos ||
            value.find('\0') != std::string::npos) return false;
        if (key == "name" && !isBookName(value)) return false;
        if (key == "author" && !isAuthor(value)) return false;
        if (key == "keyword") {
            std::vector<std::string> words;
            if (!isKeyword(value, words) || (!modify && words.size() != 1))
                return false;
        }
        token = "-" + key + "=\"" + value + "\"";
    } else {
        return false;
    }
    auto tokens = splitCommand(token);
    return tokens.size() == 1 && tokens[0] == token;
}
}

CommandResult BookstoreAdapter::invalid() {
    return {false, "", bookstore_.running()};
}

CommandResult BookstoreAdapter::execute(const std::string &command) {
    OutputCapture capture(std::cout);
    bool ok = bookstore_.execute(command);
    return {ok, capture.str(), bookstore_.running()};
}
CommandResult BookstoreAdapter::login(const std::string &id, const std::string &password) {
    if (!isUserID(id) || !isPassword(password)) return invalid();
    return execute("su " + id + " " + password);
}
CommandResult BookstoreAdapter::switchUser(const std::string &id, const std::string &password) {
    if (!isUserID(id)) return invalid();
    return password.empty() ? execute("su " + id) : login(id, password);
}
CommandResult BookstoreAdapter::logout() { return execute("logout"); }
CommandResult BookstoreAdapter::registerUser(const std::string &id, const std::string &password,
                                             const std::string &name) {
    if (!isUserID(id) || !isPassword(password) || !isUsername(name)) return invalid();
    return execute("register " + id + " " + password + " " + name);
}
CommandResult BookstoreAdapter::showBooks() { return execute("show"); }
CommandResult BookstoreAdapter::searchBooks(const std::string &field, const std::string &value) {
    std::string token;
    if (!fieldToken(field, value, false, token)) return invalid();
    return execute("show " + token);
}
CommandResult BookstoreAdapter::buyBook(const std::string &isbn, int quantity) {
    if (!isISBN(isbn) || quantity <= 0) return invalid();
    return execute("buy " + isbn + " " + std::to_string(quantity));
}
CommandResult BookstoreAdapter::selectBook(const std::string &isbn) {
    if (!isISBN(isbn)) return invalid();
    return execute("select " + isbn);
}
CommandResult BookstoreAdapter::modifyBook(
    const std::vector<std::pair<std::string,std::string>> &fields) {
    if (fields.empty()) return invalid();
    std::set<std::string> used;
    std::string command = "modify";
    for (const auto &field : fields) {
        std::string token;
        if (!used.insert(field.first).second ||
            !fieldToken(field.first, field.second, true, token)) return invalid();
        command += " " + token;
    }
    return execute(command);
}
CommandResult BookstoreAdapter::importStock(int quantity, const std::string &cost) {
    long long cents = 0;
    if (quantity <= 0 || !isTotalCost(cost, cents) || cents <= 0) return invalid();
    return execute("import " + std::to_string(quantity) + " " + cost);
}
CommandResult BookstoreAdapter::changePassword(const std::string &id,
    const std::string &oldPassword, const std::string &newPassword, bool reset) {
    if (!isUserID(id) || !isPassword(newPassword) ||
        (!reset && !isPassword(oldPassword))) return invalid();
    return execute("passwd " + id + " " +
        (reset ? "" : oldPassword + " ") + newPassword);
}
CommandResult BookstoreAdapter::addUser(const std::string &id, const std::string &password,
    const std::string &privilege, const std::string &name) {
    if (!isUserID(id) || !isPassword(password) || !isPrivilege(privilege) ||
        !isUsername(name)) return invalid();
    return execute("useradd " + id + " " + password + " " + privilege + " " + name);
}
CommandResult BookstoreAdapter::deleteUser(const std::string &id) {
    return isUserID(id) ? execute("delete " + id) : invalid();
}
CommandResult BookstoreAdapter::finance(const std::string &count) {
    if (count.empty()) return execute("show finance");
    long long n = 0;
    if (!isCount(count, n)) return invalid();
    return execute("show finance " + count);
}
CommandResult BookstoreAdapter::financeReport() { return execute("report finance"); }
CommandResult BookstoreAdapter::employeeReport() { return execute("report employee"); }
CommandResult BookstoreAdapter::systemLog() { return execute("log"); }
int BookstoreAdapter::currentPrivilege() const { return bookstore_.getCurrentPrivilege(); }
std::string BookstoreAdapter::currentUser() const { return bookstore_.getCurrentUser(); }
std::size_t BookstoreAdapter::sessionDepth() const { return bookstore_.getSessionDepth(); }
std::string BookstoreAdapter::selectedISBN() const { return bookstore_.getSelectedISBN(); }
