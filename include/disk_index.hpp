#pragma once

#include"lru_cache.hpp"

#include <fstream>
#include <string>
#include <vector>

class DiskIndex {
private:
    static constexpr int MAX_KEY_LENGTH = 261;
    static constexpr int BLOCK_SIZE = 128;

    struct Key {
        char text[MAX_KEY_LENGTH + 1]{};
    };

    struct Header {
        long long head = -1;
        long long blockCount = 0;
    };

    struct Block {
        int count = 0;
        long long next = -1;
        Key keys[BLOCK_SIZE];
        long long values[BLOCK_SIZE]{};
    };

    struct Entry {
        Key maxKey{};
        long long blockNo = -1;
    };

public:
    explicit DiskIndex(const std::string &fileName);

    bool insert(const std::string &key, long long value);
    bool erase(const std::string &key);
    bool find(const std::string &key, long long &value);

    std::vector<long long> collect(const std::string &lower, const std::string &upper);
    std::vector<long long> collectAll();

private:
    static Key makeKey(const std::string &text);
    static int compare(const Key &left, const Key &right);

    int lowerBound(const Block &block, const Key &key) const;
    long long locate(const Key &key);

    void readHeader();
    void writeHeader();
    Block readBlock(long long blockNo);
    void writeBlock(long long blockNo, const Block &block);
    long long appendBlock(const Block &block);
    void splitBlock(long long blockNo, Block &block, const Key &key, long long value);

    void buildDirectory();
    int directoryIndexOf(long long blockNo) const;

    std::fstream file_;
    Header header_{};
    std::vector<Entry> directory_;
    LRUCache<long long, Block> blockCache_{32};
};
