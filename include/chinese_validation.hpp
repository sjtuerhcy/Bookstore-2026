#pragma once

#include<string>

bool decodeUtf8(const std::string &text, int &offset, int &codePoint);
bool isHanIdeograph(int codePoint);
bool isBookText(const std::string &text);
