#pragma once

#include <string>

#include "Token.hpp"

class Lexer {
public:
    TokenStream tokenize(const std::string& line) const;
private:
    static bool isSpace(char ch) noexcept;
    static bool opensQuote(const std::string &cur) noexcept;
    static TokenType matchKeyword(const std::string& text) noexcept;
};