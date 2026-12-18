#include"account_manager.hpp"

#include<cstring>

void setText(char *destination, const std::string &text) {
    std::memcpy(destination, text.data(), text.size());
    destination[text.size()] = '\0';
}

AccountManager::AccountManager() : accounts_("accounts.dat"), accountIndex_("account.idx") {
    create("root", "sjtu", "root", 7);
}

bool AccountManager::get(const std::string &userID, AccountInfo &account) {
    long long id = -1;
    AccountRecord record;
    if (find(userID, id, record) == false) {
        return false;
    }
    account.userID = record.userID;
    account.password = record.password;
    account.username = record.username;
    account.privilege = record.privilege;
    return true;
}

bool AccountManager::create(const std::string &userID, const std::string &password,
                            const std::string &username, int privilege) {
    long long id = -1;
    AccountRecord record0;
    if (find(userID, id, record0) == false) {
        return false;
    }
    AccountRecord record;
    setText(record.userID, userID);
    setText(record.password, password);
    setText(record.username, username);
    record.privilege = privilege;
    id = accounts_.append(record);
    return accountIndex_.insert(userID, id);
}

bool AccountManager::remove(const std::string &userID) {
    return accountIndex_.erase(userID);
}

bool AccountManager::changePassword(const std::string &userID,
            const std::string &oldPassword, const std::string &newPassword) {
    long long id = -1;
    AccountRecord record;
    if (find(userID, id, record) == false) {
        return false;
    }
    if (!oldPassword.empty() && oldPassword != record.password) {
        return false;
    }
    setText(record.password, newPassword);
    accounts_.write(id, record);
    return true;
}

bool AccountManager::find(const std::string &userID, long long &id, AccountRecord &account) {
    if (!accountIndex_.find(userID, id)) {
        return false;
    }
    account = accounts_.read(id);
    return true;
}