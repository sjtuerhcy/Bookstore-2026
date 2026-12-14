#pragma once

#include<string>
#include<vector>

enum class TokenType {
    QUIT,
    EXIT,
    SU,
    USERID,
    PASSWORD,
    LOGOUT,
    REGISTER,
    USERNAME,
    PASSWD,
    CURRENTPASSWORD,
    NEWPASSWORD,
    USERADD,
    PRIVILEGE,
    DELETE,
    SHOW,
    ISBN,
    BOOKNAME,
    AUTHOR,
    KEYWORD,
    BUY,
    QUANTITY,
    SELECT,
    MODIFY,
    PRICE,
    IMPORT,
    TOTALCOST,
    FINANCE,
    COUNT,
    LOG,
    REPORT,
    EMPLOYEE,
    UNKNOWN
};

struct Token {
    TokenType type{TokenType::UNKNOWN};
    std::string text{};
    int column{0};
};

class TokenStream {
public:
    TokenStream() = default;
    explicit TokenStream(std::vector<Token>&& tokens);
    const Token* peek() const;
    const Token* get();
    bool empty() const;
    void reset();
    int position() const;
    int size() const;
    void push(Token&& token);
    const std::vector<Token>& data() const;
private:
    std::vector<Token> tokens_{};
    int cursor_{0};
};