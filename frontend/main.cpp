#include "bookstore.hpp"

#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);

    Bookstore bookstore;
    std::string line;
    while (std::getline(std::cin, line)) {
        if (!bookstore.execute(line)) {
            std::cout << "Invalid\n";
        }
        if (!bookstore.running()) {
            break;
        }
    }
    return 0;
}
