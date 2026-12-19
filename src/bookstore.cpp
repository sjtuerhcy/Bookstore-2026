#include"bookstore.hpp"
#include"validation.hpp"

#include<iostream>

int Bookstore::currentPrivilege() const {
    if (sessions_.empty()) {
        return 0;
    }
    return sessions_.back().privilege;
}

std::string Bookstore::currentUser() const {
    if (sessions_.empty()) {
        return "";
    }
    return sessions_.back().userID;
}

Bookstore::Session *Bookstore::currentSession() {
    if (sessions_.empty()) {
        return nullptr;
    }
    return &sessions_.back();
}

void Bookstore::addLog(const std::string &operation) {
    logs_.add(currentUser(), currentPrivilege(), operation);
}

bool Bookstore::execute(const std::string &line) {
    std::vector<std::string> tokens = splitCommand(line);
    if (tokens.empty()) {
        return true;
    }
    std::string &command = tokens[0];
    if (command == "quit" || command == "exit") {
        if (tokens.size() != 1) {
            return false;
        }
        running_ = false;
        return true;
    }
    if (command == "su") {
        return commandSu(tokens);
    }
    if (command == "logout") {
        return commandLogout(tokens);
    }
    if (command == "register") {
        return commandRegister(tokens);
    }
    if (command == "passwd") {
        return commandPasswd(tokens);
    }
    if (command == "useradd") {
        return commandUseradd(tokens);
    }
    if (command == "delete") {
        return commandDelete(tokens);
    }
    if (command == "show") {
        return commandShow(tokens);
    }
    if (command == "buy") {
        return commandBuy(tokens);
    }
    if (command == "select") {
        return commandSelect(tokens);
    }
    if (command == "modify") {
        return commandModify(tokens);
    }
    if (command == "import") {
        return commandImport(tokens);
    }
    if (command == "log") {
        return commandLog(tokens);
    }
    if (command == "report") {
        return commandReport(tokens);
    }
    return false;
}

bool Bookstore::commandSu(const std::vector<std::string> &tokens) {
    if (tokens.size() != 2 && tokens.size() != 3) {
        return false;
    }
    if (!isUserID(tokens[1])) {
        return false;
    }
    AccountManager::AccountInfo account;
    if (!accounts_.get(tokens[1], account)) {
        return false;
    }
    if (tokens.size() == 3) {
        if (tokens[2] != account.password) {
            return false;
        }
    }
    else {
        if (currentPrivilege() <= account.privilege) {
            return false;
        }
    }
    Session session;
    session.userID = tokens[1];
    session.privilege = account.privilege;
    sessions_.push_back(session);
    addLog("su " + tokens[1]);
    return true;
}

bool Bookstore::commandLogout(const std::vector<std::string> &tokens) {
    if (tokens.size() != 1) {
        return false;
    }
    if (sessions_.empty()) {
        return false;
    }
    sessions_.pop_back();
    return true;
}

bool Bookstore::commandRegister(const std::vector<std::string> &tokens) {
    if (tokens.size() != 4) {
        return false;
    }
    if (!isUserID(tokens[1]) || !isPassword(tokens[2]) || !isUsername(tokens[3])) {
        return false;
    }
    if (!accounts_.create(tokens[1], tokens[2], tokens[3], 1)) {
        return false;
    }
    addLog("register " + tokens[1]);
    return true;
}

bool Bookstore::commandPasswd(const std::vector<std::string> &tokens) {
    if (tokens.size() != 3 && tokens.size() != 4) {
        return false;
    }
    if (!isUserID(tokens[1]) || !isPassword(tokens[2]) || currentPrivilege() < 1) {
        return false;
    }
    std::string const &newPassword = tokens.back();
    if (tokens.size() == 3) {
        if (sessions_.empty() || sessions_.back().privilege != 7) {
            return false;
        }
        if (!accounts_.changePassword(tokens[1], "", newPassword)) {
            return false;
        }
    }
    else {
        if (!isPassword(tokens[3])) {
            return false;
        }
        if (!accounts_.changePassword(tokens[1], tokens[2], newPassword)) {
            return false;
        }
    }
    addLog("passwd " + tokens[1]);
    return true;
}

bool Bookstore::commandUseradd(const std::vector<std::string> &tokens) {
    if (tokens.size() != 5) {
        return false;
    }
    if (sessions_.empty() || !isUserID(tokens[1]) || !isPassword(tokens[2]) || !isPrivilege(tokens[3]) || !isUsername(tokens[4])) {
        return false;
    }
    if (tokens[3][0] - '0' >= sessions_.back().privilege) {
        return false;
    }
    if (!accounts_.create(tokens[1], tokens[2], tokens[4], tokens[3][0] - '0')) {
        return false;
    }
    addLog("useradd " + tokens[1] + " privilege " + tokens[3]);
    return true;
}

bool Bookstore::commandDelete(const std::vector<std::string> &tokens) {
    if (currentPrivilege() != 7 || tokens.size() != 2 || !isUserID(tokens[1])) {
        return false;
    }
    AccountManager::AccountInfo account;
    if (!accounts_.get(tokens[1], account)) {
        return false;
    }
    for (Session &session : sessions_) {
        if (session.userID == tokens[1]) {
            return false;
        }
    }
    if (!accounts_.remove(tokens[1])) {
        return false;
    }
    addLog("delete " + tokens[1]);
    return true;
}

bool Bookstore::commandShow(const std::vector<std::string> &tokens) {
    if (tokens.size() >= 2 && tokens[1] == "finance") {
        return commandFinance(tokens);
    }
    if (currentPrivilege() < 1) {
        return false;
    }
    if (tokens.size() == 1) {
        books_.showAll();
        return true;
    }
    if (tokens.size() != 2) {
        return false;
    }
    BookField field = books_.parseFieldToken(tokens[1], false);
    if (field.type == BookFieldType::INVALID) {
        return false;
    }
    if (field.type == BookFieldType::KEYWORD) {
        std::vector<std::string> keywords;
        if (!isKeyword(field.value, keywords) || keywords.size() != 1) {
            return false;
        }
    }
    books_.showByField(field);
    return true;
}

bool Bookstore::commandBuy(const std::vector<std::string> &tokens) {
    if (currentPrivilege() < 1) {
        return false;
    }
    if (tokens.size() != 3) {
        return false;
    }
    long long quantity = 0;
    if (!isISBN(tokens[1]) || !isQuantity(tokens[2], quantity) || quantity <= 0) {
        return false;
    }
    long long total = 0;
    if (!books_.buy(tokens[1], quantity, total)) {
        return false;
    }
    finances_.addSale(tokens[1], quantity, total);
    std::cout << moneyText(total) << '\n';
    addLog("buy " + tokens[1] + " " + std::to_string(quantity));
    return true;
}

bool Bookstore::commandSelect(const std::vector<std::string> &tokens) {
    if (currentPrivilege() < 3) {
        return false;
    }
    if (tokens.size() != 2) {
        return false;
    }
    if (!isISBN(tokens[1])) {
        return false;
    }
    if (!books_.selectBook(tokens[1])) {
        return false;
    }
    if (sessions_.empty()) {
        return false;
    }
    Session *session = currentSession();
    if (session == nullptr) {
        return false;
    }
    session->selectedISBN = tokens[1];
    addLog("select " + tokens[1]);
    return true;
}

bool Bookstore::commandModify(const std::vector<std::string> &tokens) {
    if (currentPrivilege() < 3) {
        return false;
    }
    if (tokens.size() < 2) {
        return false;
    }
    Session *session = currentSession();
    if (session == nullptr || session->selectedISBN.empty()) {
        return false;
    }
    std::vector<BookField> fields;
    bool used[5] = {};
    for (int i = 1; i < tokens.size(); i++) {
        BookField field = books_.parseFieldToken(tokens[i], true);
        if (field.type == BookFieldType::INVALID) {
            return false;
        }
        int type = static_cast<int>(field.type);
        if (type < 0 || type >= 5 || used[type]) {
            return false;
        }
        used[type] = true;
        if (field.type == BookFieldType::KEYWORD) {
            std::vector<std::string> keywords;
            if (!isKeyword(field.value, keywords)) {
                return false;
            }
        }
        fields.push_back(field);
    }
    std::string oldISBN = session->selectedISBN;
    std::string newISBN;
    if (!books_.modify(oldISBN, fields, newISBN)) {
        return false;
    }
    for (Session &login : sessions_) {
        if (login.selectedISBN == oldISBN) {
            login.selectedISBN = newISBN;
        }
    }
    addLog("modify " + newISBN);
    return true;
}

bool Bookstore::commandImport(const std::vector<std::string> &tokens) {
    if (currentPrivilege() < 3) {
        return false;
    }
    if (tokens.size() != 3) {
        return false;
    }
    Session *session = currentSession();
    if (session == nullptr || session->selectedISBN.empty()) {
        return false;
    }
    long long quantity = 0;
    if (!isQuantity(tokens[1], quantity) || quantity <= 0) {
        return false;
    }
    long long totalCost = 0;
    if (!isTotalCost(tokens[2], totalCost) || totalCost <= 0) {
        return false;
    }
    if (!books_.importBook(session->selectedISBN, quantity)) {
        return false;
    }
    finances_.addImport(session->selectedISBN, quantity, totalCost);
    addLog("import " + tokens[1]);
    return true;
}

bool Bookstore::commandFinance(const std::vector<std::string> &tokens) {
    if (currentPrivilege() != 7) {
        return false;
    }
    if (tokens.size() == 2) {
        return finances_.show(-1);
    }
    if (tokens.size() != 3) {
        return false;
    }
    long long count = 0;
    if (!isCount(tokens[2], count)) {
        return false;
    }
    return finances_.show(count);
}

bool Bookstore::commandReport(const std::vector<std::string> &tokens) {
    if (currentPrivilege() != 7 || tokens.size() != 2) {
        return false;
    }
    if (tokens[1] == "finance") {
        finances_.report();
        return true;
    }
    if (tokens[1] == "employee") {
        logs_.reportEmployee();
        return true;
    }
    return false;
}

bool Bookstore::commandLog(const std::vector<std::string> &tokens) {
    if (currentPrivilege() != 7 || tokens.size() != 1) {
        return false;
    }
    logs_.show();
    return true;
}