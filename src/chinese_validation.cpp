#include"chinese_validation.hpp"

bool decodeUtf8(const std::string &text, int &offset, int &codePoint) {
    unsigned char first = static_cast<unsigned char>(text[offset]);
    if (first <= 0x7F) { //0xxxxxxx
        codePoint = first;
        offset++;
        return true;
    }
    int length = 0;
    int minimum = 0;
    if (first >= 0xC2 && first <= 0xDF) { //110xxxxx 10xxxxxx
        length = 2;
        codePoint = first & 0x1F;
        minimum = 0x80; //2 字节不该表示 U+007F 及以下
    }
    else if (first >= 0xE0 && first <= 0xEF) { //1110xxxx 10xxxxxx 10xxxxxx
        length = 3;
        codePoint = first & 0x0F;
        minimum = 0x800; //3 字节不该表示 U+07FF 及以下
    }
    else if (first >= 0xF0 && first <= 0xF4) { //11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
        length = 4;
        codePoint = first & 0x07;
        minimum = 0x10000; //4 字节不该表示 U+FFFF 及以下
    }
    else {
        return false;
    }
    if (offset + length > text.size()) {
        return false;
    }
    for (int i = 1; i < length; i++) { //接续字节
        unsigned char byte = static_cast<unsigned char>(text[offset + i]);
        if ((byte & 0xC0) != 0x80) { //最高两位必须是10
            return false;
        }
        codePoint = (codePoint << 6) | (byte & 0x3F); //把x拼起来
    }
    if (codePoint < minimum || codePoint > 0x10FFFF ||
        (codePoint >= 0xD800 && codePoint <= 0xDFFF)) {
        return false;
    }
    offset += length;
    return true;
}

bool isHanIdeograph(int codePoint) {
    return (codePoint >= 0x3400 && codePoint <= 0x4DBF) ||
        (codePoint >= 0x4E00 && codePoint <= 0x9FFF) ||
        (codePoint >= 0xFA0E && codePoint <= 0xFA0F) ||
        codePoint == 0xFA11 ||
        (codePoint >= 0xFA13 && codePoint <= 0xFA14) ||
        codePoint == 0xFA1F || codePoint == 0xFA21 ||
        (codePoint >= 0xFA23 && codePoint <= 0xFA24) ||
        (codePoint >= 0xFA27 && codePoint <= 0xFA29) ||
        (codePoint >= 0x20000 && codePoint <= 0x2A6DF) ||
        (codePoint >= 0x2A700 && codePoint <= 0x2B81E) ||
        (codePoint >= 0x2B820 && codePoint <= 0x2CEAD) ||
        (codePoint >= 0x2CEB0 && codePoint <= 0x2EBE0) ||
        (codePoint >= 0x2EBF0 && codePoint <= 0x2EE5D) ||
        (codePoint >= 0x30000 && codePoint <= 0x3134A) ||
        (codePoint >= 0x31350 && codePoint <= 0x33479);
}

bool isBookText(const std::string &text) {
    if (text.size() == 0) {
        return false;
    }
    int offset = 0;
    int count = 0;
    while (offset < text.size()) {
        int codePoint = 0;
        if (!decodeUtf8(text, offset, codePoint)) {
            return false;
        }
        bool ascii = codePoint >= 33 && codePoint <= 126 && codePoint != '"';
        bool special = codePoint == 0x00B7 || codePoint == 0x2014 ||
            codePoint == 0xFF08 || codePoint == 0xFF09 || codePoint == 0xFF1A;
        if (!ascii && !special && !isHanIdeograph(codePoint)) {
            return false;
        }
        count++;
        if (count > 60) {
            return false;
        }
    }
    return true;
}
