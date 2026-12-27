#pragma once

#include "account_manager.hpp"
#include "book_manager.hpp"
#include "finance_manager.hpp"
#include "log_manager.hpp"

#include <string>
#include <vector>
#include <cstddef>

class Bookstore {
public:
    Bookstore() = default;

    bool execute(const std::string &line);
    bool running() {
        return running_;
    }

    // 提供给图形化前端的只读会话查询接口
    int getCurrentPrivilege() const {
        return currentPrivilege();
    }

    std::string getCurrentUser() const {
        return currentUser();
    }

    std::size_t getSessionDepth() const {
        return sessions_.size();
    }

    std::string getSelectedISBN() const {
        if (sessions_.empty()) {
            return "";
        }
        return sessions_.back().selectedISBN;
    }
private:
    struct Session {
        std::string userID;
        int privilege = 0;
        std::string selectedISBN;
    };
    bool running_ = true;
    int currentPrivilege() const;
    std::string currentUser() const;
    Session *currentSession();
    void addLog(const std::string &operation);

    bool commandSu(const std::vector<std::string> &tokens);
    bool commandLogout(const std::vector<std::string> &tokens);
    bool commandRegister(const std::vector<std::string> &tokens);
    bool commandPasswd(const std::vector<std::string> &tokens);
    bool commandUseradd(const std::vector<std::string> &tokens);
    bool commandDelete(const std::vector<std::string> &tokens);
    bool commandShow(const std::vector<std::string> &tokens);
    bool commandBuy(const std::vector<std::string> &tokens);
    bool commandSelect(const std::vector<std::string> &tokens);
    bool commandModify(const std::vector<std::string> &tokens);
    bool commandImport(const std::vector<std::string> &tokens);
    bool commandFinance(const std::vector<std::string> &tokens);
    bool commandReport(const std::vector<std::string> &tokens);
    bool commandLog(const std::vector<std::string> &tokens);

    AccountManager accounts_;
    BookManager books_;
    FinanceManager finances_;
    LogManager logs_;
    std::vector<Session> sessions_;
};
