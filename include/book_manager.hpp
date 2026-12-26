#pragma once

#include "disk_index.hpp"
#include "record_file.hpp"

#include <string>
#include <vector>

enum class BookFieldType {
    ISBN,
    NAME,
    AUTHOR,
    KEYWORD,
    PRICE,
    INVALID
};

struct BookField {
    BookFieldType type = BookFieldType::INVALID;
    std::string value;
};

class BookManager {
public:
    BookManager();

    bool selectBook(const std::string &isbn);
    void showAll();
    void showByField(const BookField &field);
    bool buy(const std::string &isbn, long long quantity, long long &total);
    bool modify(const std::string &selectedISBN, const std::vector<BookField> &fields, std::string &newISBN);
    bool importBook(const std::string &selectedISBN, long long quantity);
    BookField parseFieldToken(const std::string &token, bool allowPrice);
private:
    struct BookRecord {
        char isbn[21]{};
        char name[241]{};
        char author[241]{};
        char keyword[241]{};
        long long quantity = 0;
        long long price = 0;
    };

    bool find(const std::string &isbn, long long &id, BookRecord &book);
    void printBook(const BookRecord &book);
    std::string secondaryKey(const std::string &fieldValue, const std::string &isbn) const;
    void addIndexes(const BookRecord &book, long long id);
    void removeIndexes(const BookRecord &book);
    bool quotedValue(const std::string &token, const std::string &prefix, std::string &value);

    RecordFile<BookRecord> books_;
    DiskIndex isbnIndex_;
    DiskIndex nameIndex_;
    DiskIndex authorIndex_;
    DiskIndex keywordIndex_;
};
