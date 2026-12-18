#pragma once

#include "disk_index.hpp"
#include "record_file.hpp"

#include <string>

class AccountManager {
public:
    struct AccountInfo {
        std::string userID;
        std::string password;
        std::string username;
        int privilege = 0;
    };

    AccountManager();

    bool get(const std::string &userID, AccountInfo &account);
    bool create(const std::string &userID, const std::string &password, const std::string &username, int privilege);
    bool remove(const std::string &userID);
    bool changePassword(const std::string &userID, const std::string &oldPassword, const std::string &newPassword);

private:
    struct AccountRecord {
        char userID[31]{};
        char password[31]{};
        char username[31]{};
        int privilege = 0;
    };

    bool find(const std::string &userID, long long &id, AccountRecord &account);

    RecordFile<AccountRecord> accounts_;
    DiskIndex accountIndex_;
};
