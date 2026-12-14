#include "Lexer.hpp"
#include "Error.hpp"

#include <unordered_map>
#include <string>

const std::unordered_map<std::string, TokenType> TABLE = {
    {"quit", TokenType::QUIT},
    {"exit", TokenType::EXIT},
    {"su", TokenType::SU},
    {"logout", TokenType::LOGOUT},
    {"register", TokenType::REGISTER},
    {"passwd", TokenType::PASSWD},
    {"useradd", TokenType::USERADD},
    {"delete", TokenType::DELETE},
    {"show", TokenType::SHOW},
    {"buy", TokenType::BUY},
    {"select", TokenType::SELECT},
    {"modify", TokenType::MODIFY},
    {"import", TokenType::IMPORT},
//    {"finance", TokenType::FINANCE},
//    {"employee", TokenType::EMPLOYEE},
    {"log", TokenType::LOG},
    {"report", TokenType::REPORT}
};

TokenStream Lexer::tokenize(const std::string& line) const {
    std::vector<Token> tokens;
    std::string cur;
    int curColumn = 0;
    bool inQuote = false;
    int n = line.size();
    for (int i = 0; i <= n; i++) {
        char ch = ' ';
        if (i < n) {
            ch = line[i];
        }
        bool atEnd = (i == n);
        bool finish = false;
        if (inQuote) {
            if (atEnd) {
                finish = true;
            } else if (ch == '"') {
                inQuote = false;
            } else {
                cur += ch;
            }
        } else if (isSpace(ch)) {
            finish = true;
        } else if (ch == '"' && opensQuote(cur)) {
            inQuote = true;
        } else {
            if (cur.empty()) {
                curColumn = i;
            }
            cur += ch;
        }
        if (finish && !cur.empty()) {
            Token token;
            token.text = cur;
            token.column = curColumn;
            if (tokens.empty()) {
                token.type = matchKeyword(cur);
            }
            cur.clear();
            tokens.push_back(token);
        }
    }
    return TokenStream(std::move(tokens));
}

bool Lexer::isSpace(char ch) noexcept {
    return ch == ' ';
}

bool Lexer::opensQuote(const std::string &cur) noexcept {
    return cur == "-name=" || cur == "-author=" || cur == "-keyword=";
}

TokenType Lexer::matchKeyword(const std::string& text) noexcept {
    auto it = TABLE.find(text);
    if (it != TABLE.end()) {
        return it->second;
    }
    return TokenType::UNKNOWN;
}