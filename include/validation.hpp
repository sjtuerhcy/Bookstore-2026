#pragma once

#include "book_manager.hpp"

#include <string>
#include <vector>

bool isUserID(const std::string &text);
bool isPassword(const std::string &text);
bool isUsername(const std::string &text);
bool isPrivilege(const std::string &text);
bool isISBN(const std::string &text);
bool isBookName(const std::string &text);
bool isAuthor(const std::string &text);
bool isKeyword(const std::string &text, std::vector<std::string> &keywords);
bool isQuantity(const std::string &text, long long &quantity);
bool isPrice(const std::string &text, double &price);
bool isTotalCost(const std::string &text, double &totalcost);
bool isCount(const std::string &text, long long &count);
std::vector<std::string> splitCommand(const std::string &line);