#include"book_manager.hpp"
#include"validation.hpp"

#include<iostream>

BookManager::BookManager() : books_("books.dat"), isbnIndex_("isbn.idx"),
    nameIndex_("name.idx"), authorIndex_("author.idx"), keywordIndex_("keyword.idx") {}

bool BookManager::find(const std::string &isbn, long long &id, BookRecord &book) {
    if (!isbnIndex_.find(isbn, id)) {
        return false;
    }
    book = books_.read(id);
    return true;
}

void BookManager::printBook(const BookRecord &book) {
    std::cout << book.isbn << '\t' << book.name << '\t' << book.author << '\t' << book.keyword
      << '\t' << moneyText(book.price) << '\t' << book.quantity << '\n';
}

std::string BookManager::secondaryKey(const std::string &fieldValue, const std::string &isbn) const {
    return fieldValue + '\x01' + isbn;
}

bool BookManager::selectBook(const std::string &isbn) {
    long long id = -1;
    BookRecord book;
    if (find(isbn, id, book)) {
        return true;
    }
    //没有就建
    BookRecord record{};
    setText(record.isbn, isbn);
    id = books_.append(record);
    isbnIndex_.insert(isbn, id);
    return true;
}

void BookManager::showAll() {
    std::vector<long long> ids = isbnIndex_.collectAll();
    for (long long id : ids) {
        printBook(books_.read(id));
    }
    if (ids.empty()) {
        std::cout << '\n';
    }
}

void BookManager::showByField(const BookField &field) {
    if (field.type == BookFieldType::ISBN) {
        long long id = -1;
        BookRecord book;
        if (find(field.value, id, book)) {
            printBook(book);
        }
        else {
            std::cout << '\n';
        }
        return;
    }
    DiskIndex *index = nullptr;
    if (field.type == BookFieldType::NAME) {
        index = &nameIndex_;
    }
    else if (field.type == BookFieldType::AUTHOR) {
        index = &authorIndex_;
    }
    else if (field.type == BookFieldType::KEYWORD) {
        index = &keywordIndex_;
    }
    else {
        return;
    }
    const std::vector<long long> ids = 
        index->collect(field.value + '\x01', field.value + '\x02');
    for (long long id : ids) {
        printBook(books_.read(id));
    }
    if (ids.empty()) {
        std::cout << '\n';
    }
}

bool BookManager::buy(const std::string &isbn, long long quantity, __int128 &total) {
    if (quantity <= 0) {
        return false;
    }
    long long id = -1;
    BookRecord book;
    if (!find(isbn, id, book) || book.quantity < quantity) {
        return false;
    }
    total = static_cast<__int128>(book.price) * quantity;
    book.quantity -= quantity;
    books_.write(id, book);
    return true;
}

bool BookManager::importBook(const std::string &selectedISBN, long long quantity) {
    if (quantity <= 0) {
        return false;
    }
    long long id = -1;
    BookRecord book;
    if (!find(selectedISBN, id, book)) {
        return false;
    }
    book.quantity += quantity;
    books_.write(id, book);
    return true;
}

void BookManager::addIndexes(const BookRecord &book, long long id) {
    isbnIndex_.insert(book.isbn, id);
    if (book.name[0] != '\0') {
        nameIndex_.insert(secondaryKey(book.name, book.isbn), id);
    }
    if (book.author[0] != '\0') {
        authorIndex_.insert(secondaryKey(book.author, book.isbn), id);
    }
    std::vector<std::string> keywords;
    if (book.keyword[0] != '\0' && isKeyword(book.keyword, keywords)) {
        for (const std::string &keyword : keywords) {
            keywordIndex_.insert(secondaryKey(keyword, book.isbn), id);
        }
    }
}

void BookManager::removeIndexes(const BookRecord &book) {
    isbnIndex_.erase(book.isbn);
    if (book.name[0] != '\0') {
        nameIndex_.erase(secondaryKey(book.name, book.isbn));
    }
    if (book.author[0] != '\0') {
        authorIndex_.erase(secondaryKey(book.author, book.isbn));
    }
    std::vector<std::string> keywords;
    if (book.keyword[0] != '\0' && isKeyword(book.keyword, keywords)){
        for (std::string keyword : keywords) {
            keywordIndex_.erase(secondaryKey(keyword, book.isbn));
        }
    }
}

bool BookManager::modify(const std::string &selectedISBN, const std::vector<BookField> &fields, std::string &newISBN) {
    if (selectedISBN.empty() || fields.empty()) {
        return false;
    }
    long long id = -1;
    BookRecord book;
    if (!find(selectedISBN, id, book)) {
        return false;
    }
    bool used[5] = {};
    std::string values[5];
    for (const BookField &field : fields) {
        int type = static_cast<int>(field.type);
        if (type < 0 || type >= 5 || used[type]) {
            return false;
        }
        used[type] = true;
        values[type] = field.value;
    }
    if (used[0]) {
        if (values[0] == selectedISBN) {
            return false;
        }
        long long otherID = -1;
        if (isbnIndex_.find(values[0], otherID)) {
            return false;
        }
    }
    BookRecord modified = book;
    if (used[0]) {
        setText(modified.isbn, values[0]);
    }
    if (used[1]) {
        setText(modified.name, values[1]);
    }
    if (used[2]) {
        setText(modified.author, values[2]);
    }
    if (used[3]) {
        setText(modified.keyword, values[3]);
    }
    if (used[4]) {
        long long price = 0;
        if (isPrice(values[4], price)) {
            modified.price = price;
        }
    }
    removeIndexes(book);
    addIndexes(modified, id);
    books_.write(id, modified);
    newISBN = modified.isbn;
    return true;
}

const std::string isbnPrefix = "-ISBN=";
const std::string namePrefix = "-name=";
const std::string authorPrefix = "-author=";
const std::string keywordPrefix = "-keyword=";
const std::string pricePrefix = "-price=";

bool BookManager::quotedValue(const std::string &token, const std::string &prefix, std::string &value) {
    if (token.compare(0, prefix.size(), prefix) != 0) {
        return false;
    }
    if (token.size() < prefix.size() + 2) {
        return false;
    }
    if (token[prefix.size()] != '"' || token.back() != '"') {
        return false;
    }
    value = token.substr(prefix.size() + 1, token.size() - prefix.size() - 2);
    return true;
}

BookField BookManager::parseFieldToken(const std::string &token, bool allowPrice) {
    BookField field;
    if (token.compare(0, isbnPrefix.size(), isbnPrefix) == 0) {
        field.value = token.substr(isbnPrefix.size());
        if (isISBN(field.value)) {
            field.type = BookFieldType::ISBN;
        }
        return field;
    }
    if (quotedValue(token, namePrefix, field.value)) {
        if (isBookName(field.value)) {
            field.type = BookFieldType::NAME;
        }
        return field;
    }
    if (quotedValue(token, authorPrefix, field.value)) {
        if (isAuthor(field.value)) {
            field.type = BookFieldType::AUTHOR;
        }
        return field;
    }
    if (quotedValue(token, keywordPrefix, field.value)) {
        std::vector<std::string> keywords;
        if (isKeyword(field.value, keywords)) {
            field.type = BookFieldType::KEYWORD;
        }
        return field;
    }
    if (allowPrice && token.compare(0, pricePrefix.size(), pricePrefix) == 0) {
        field.value = token.substr(pricePrefix.size());
        long long cents = 0;
        if (isPrice(field.value, cents)) {
            field.type = BookFieldType::PRICE;
        }
    }
    return field;
}