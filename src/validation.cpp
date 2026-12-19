#include"validation.hpp"

#include<cstring>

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
    if (text[0] == '1' || text[0] == '3' || text[0] == '7') {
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
    if (text.empty() || text.size() > 60) {
        return false;
    }
    for (unsigned char c : text) {
        if (c < 33 || c > 126 || c == '"') {
            return false;
        }
    }
    return true;
}

bool isAuthor(const std::string &text) {
    return isBookName(text);
}

bool isKeyword(const std::string &text, std::vector<std::string> &keywords) {
    keywords.clear();
    if (!isBookName(text)) {
        return false;
    }
    std::string cur;
    for (char c : text) {
        if (c == '|') {
            if (cur.empty()) {
                return false;
            }
            keywords.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    if (cur.empty()) {
        return false;
    }
    keywords.push_back(cur);
    for (int i = 0; i < keywords.size(); i++) {
        for (int j = 0; j < i; j++) {
            if (keywords[i] == keywords[j]) {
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

bool isPrice(const std::string &text, long long &cents) {
    cents = 0;
    if (text.size() == 0 || text.size() > 13 || text[0] == '.') {
        return false;
    }
    long long integerPart = 0;
    long long fractionPart = 0;
    int fractionDigits = 0;
    bool dot = false;
    for (int i = 0; i < text.size(); i++) {
        if (text[i] == '.') {
            if (dot || i + 3 < text.size() || i + 1 == text.size()) {
                return false;
            }
            dot = true;
            continue;
        }
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        if (!dot) {
            integerPart = integerPart * 10 + (text[i] - '0');
        }
        else {
            fractionDigits++;
            fractionPart = fractionPart * 10 + (text[i] - '0');
        }
    }
    cents = integerPart * 100;
    if (fractionDigits == 1) {
        cents += fractionPart * 10;
    }
    else if (fractionDigits == 2) {
        cents += fractionPart;
    }
    return true;
}

bool isTotalCost(const std::string &text, long long &cents) {
    return isPrice(text, cents);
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
            if (quoted) {
                quoted = false;
            }
            else if (cur == "-name=\"" || cur == "-author=\"" || cur == "-keyword=\"") {
                quoted = true;
            }
        }
    }
    if (!cur.empty()) {
        tokens.push_back(cur);
    }
    return tokens;
}

std::string moneyText(const long long &cents) {
    long long intergerPart = cents / 100;
    int fraction = cents % 100;
    std::string text = std::to_string(intergerPart);
    text += '.';
    text += static_cast<char>('0' + fraction / 10);
    text += static_cast<char>('0' + fraction % 10);
    return text;
}

void setText(char *destination, const std::string &text) {
    std::memcpy(destination, text.data(), text.size());
    destination[text.size()] = '\0';
}