#include"validation.hpp"

bool isUserID(const std::string &text) {
    if (text.size() == 0 || text.size() > 30) {
        return false;
    }
    for (int i = 0; i < text.size(); i++) {
        char c = text[i];
        bool lower = c >= 'a' && c <= 'z';
        bool upper = c >= 'A' && c <= 'Z';
        bool digit = c >= '0' && c <= '9';
        if (!lower && !upper && !digit && c != '_') {
            return false;
        }
    }
    return true;
}

bool isPassword(const std::string &text) {
    return isUserID(text);
}

bool isUsername(const std::string &text) {
    if (text.size() == 0 || text.size() > 30) {
        return false;
    }
    for (int i = 0; i < text.size(); i++) {
        if (text[i] < 33 || text[i] > 126) {
            return false;
        }
    }
    return true;
}

bool isPrivilege(const std::string &text) {
    if (text.size() != 1) {
        return false;
    }
    if (text[0] == 0 || text[0] == 1 || text[0] == 3 || text[0] == 7) {
        return true;
    }
    return false;
}

bool isISBN(const std::string &text) {
    if (text.size() == 0 || text.size() > 20) {
        return false;
    }
    for (int i = 0; i < text.size(); i++) {
        if (text[i] < 33 || text[i] > 126) {
            return false;
        }
    }
    return true;
}

bool isBookName(const std::string &text) {
    if (text.size() == 0 || text.size() > 60) {
        return false;
    }
    for (int i = 0; i < text.size(); i++) {
        if (text[i] < 33 || text[i] > 126 || text[i] == '"') {
            return false;
        }
    }
    return true;
}

bool isAuthor(const std::string &text) {
    return isBookName(text);
}

bool isKeyword(const std::string &text, std::vector<std::string> &keywords) {
    if (!isBookName(text)) {
        return false;
    }
    std::string cur;
    for (int i = 0; i < text.size(); i++) {
        if (text[i] == '|') {
            keywords.push_back(cur);
            cur.clear();
        }
        else {
            cur += text[i];
        }
    }
    keywords.push_back(cur);
    for (int i = 0; i < keywords.size(); i++) {
        if (keywords[i].empty()) {
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (keywords[j] == keywords[i]) {
                return false;
            }
        }
    }
    return true;
}

bool isQuantity(const std::string &text, long long &quantity) {
    quantity = 0;
    if (text.size() == 0 || text.size() > 10) {
        return false;
    }
    for (int i = 0; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            quantity = 0;
            return false;
        }
        quantity *= 10;
        quantity += text[i] - '0';
    }
    if (quantity > 2147483647) {
        quantity = 0;
        return false;
    }
    return true;
}

bool isPrice(const std::string &text, double &price) {
    price = 0;
    if (text.size() == 0 || text.size() > 13 || text[0] == '.') {
        return false;
    }
    bool flag = false;
    int pos = 0;
    for (int i = 0; i < text.size(); i++) {
        if (text[i] == '.') {
            pos = i;
            if (flag || i + 3 < text.size() || i + 1 == text.size()) {
                return false;
            }
            else {
                flag = true;
            }
            continue;
        }
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        if (!flag) {
            price *= 10;
            price += text[i] - '0';
        }
        else {
            price += ((i - pos == 1) ? 0.1 : 0.01) * (text[i] - '0');
        }
    }
    return true;
}

bool isTotalCost(const std::string &text, double &totalcost) {
    return isPrice(text, totalcost);
}

bool isCount(const std::string &text, long long &count) {
    return isQuantity(text, count);
}

std::vector<std::string> splitCommand(const std::string &line) {
    std::vector<std::string> tokens;
    std::string cur;
    bool quoted = false;
    for (char c : line) {
        if (c == ' ' && quoted == false) {
            if (!cur.empty()) {
                tokens.push_back(cur);
                cur.clear();
            }
            continue;
        }
        cur += c;
        if (c == '"') {
            quoted = !quoted;
        }
    }
    if (!cur.empty()) {
        tokens.push_back(cur);
    }
    return tokens;
}