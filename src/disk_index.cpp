#include"disk_index.hpp"

#include<cstring>

DiskIndex::DiskIndex(const std::string &fileName) {
    file_.open(fileName, std::ios::in | std::ios::out | std::ios::binary);
    if (!file_) {
        file_.open(fileName, std::ios::in | std::ios::out | std::ios::binary | std::ios::trunc);
    }
    file_.seekg(0, std::ios::end);
    if (file_.tellg() == 0) {
        header_.head = -1;
        header_.blockCount = 0;
        writeHeader();
        buildDirectory();
        return;
    }
    readHeader();
    buildDirectory();
}

void DiskIndex::readHeader() {
    file_.seekg(0);
    file_.read(reinterpret_cast<char *>(&header_), sizeof(Header));
}

void DiskIndex::writeHeader() {
    file_.seekp(0);
    file_.write(reinterpret_cast<char *>(&header_), sizeof(Header));
}

DiskIndex::Block DiskIndex::readBlock(long long blockNo) {
    const Block* p = blockCache_.get(blockNo);
    if (p != nullptr) {
        return *p;
    }
    Block block{};
    file_.seekg(sizeof(Header) + blockNo * sizeof(Block));
    file_.read(reinterpret_cast<char *>(&block), sizeof(Block));
    blockCache_.put(blockNo, block);
    return block;
}

void DiskIndex::writeBlock(long long blockNo, const Block &block) {
    file_.seekp(sizeof(Header) + blockNo * sizeof(Block));
    file_.write(reinterpret_cast<const char *>(&block), sizeof(Block));
    blockCache_.updateIfPresent(blockNo, block);
}

long long DiskIndex::appendBlock(const Block &block) {
    file_.seekp(0, std::ios::end);
    long long blockNo = ((unsigned long long)file_.tellp() - sizeof(Header)) / sizeof(Block);
    file_.write(reinterpret_cast<const char *>(&block), sizeof(Block));
    return blockNo;
}

void DiskIndex::buildDirectory() {
    directory_.clear();
    long long blockNo = header_.head;
    while (blockNo >= 0) {
        Block block = readBlock(blockNo);
        if (block.count > 0) {
            Entry entry;
            entry.maxKey = block.keys[block.count - 1];
            entry.blockNo = blockNo;
            directory_.push_back(entry);
        }
        blockNo = block.next;
    }
}

int DiskIndex::directoryIndexOf(long long blockNo) const {
    for (int i = 0; i < directory_.size(); i++) {
        if (directory_[i].blockNo == blockNo) {
            return i;
        }
    }
    return -1;
}

DiskIndex::Key DiskIndex::makeKey(const std::string &text) {
    Key key{};
    for (int i = 0; i < text.size(); i++) {
        key.text[i] = text[i];
    }
    return key;
}

int DiskIndex::compare(const Key &left, const Key &right) {
    return std::strcmp(left.text, right.text);
}

int DiskIndex::lowerBound(const Block &block, const Key &key) const {
    int low = 0;
    int high = block.count;
    while (low < high) {
        int mid = (low + high) / 2;
        if (compare(block.keys[mid], key) < 0) {
            low = mid + 1;
        }
        else {
            high = mid;
        }
    }
    return low;
}

long long DiskIndex::locate(const Key &key) {
    int count =  directory_.size();
    if (count == 0) {
        return -1;
    }
    int low = 0, high = count;
    while (low < high) {
        int mid = (low + high) / 2;
        if (compare(directory_[mid].maxKey, key) < 0) {
            low = mid + 1;
        }
        else {
            high = mid;
        }
    }
    if (low == count) {
        return directory_[count - 1].blockNo;
    }
    return directory_[low].blockNo;
}

bool DiskIndex::find(const std::string &key, long long &value) {
    Key target = makeKey(key);
    long long blockNo = locate(target);
    if (blockNo < 0) {
        return false;
    }
    Block block = readBlock(blockNo);
    int pos = lowerBound(block, target);
    if (pos < block.count && compare(block.keys[pos], target) == 0) {
        value = block.values[pos];
        return true;
    }
    return false;
}

bool DiskIndex::insert(const std::string &key, long long value) {
    Key target = makeKey(key);
    if (directory_.empty()) {
        Block block{};
        block.count = 1;
        block.next = -1;
        block.keys[0] = target;
        block.values[0] = value;
        header_.head = appendBlock(block);
        writeHeader();
        Entry entry;
        entry.maxKey = target;
        entry.blockNo = header_.head;
        directory_.push_back(entry);
        return true;
    }
    long long blockNo = locate(target);
    Block block = readBlock(blockNo);
    int pos = lowerBound(block, target);
    if (pos < block.count && compare(block.keys[pos], target) == 0) {
        return false;
    }
    if (block.count == BLOCK_SIZE) {
        splitBlock(blockNo, block, target, value);
        return true;
    }
    for (int i = block.count; i > pos; i--) {
        block.keys[i] = block.keys[i - 1];
        block.values[i] = block.values[i - 1];
    }
    block.keys[pos] = target;
    block.values[pos] = value;
    block.count++;
    writeBlock(blockNo, block);
    int index = directoryIndexOf(blockNo);
    directory_[index].maxKey = block.keys[block.count - 1];
    return true;
}

void DiskIndex::splitBlock(long long blockNo, Block &block, const Key &key, long long value) {
    Key tempKeys[BLOCK_SIZE + 1];
    long long tempValues[BLOCK_SIZE + 1];
    int pos = lowerBound(block, key);
    int filled = 0;
    for (int i = 0; i < pos; i++) {
        tempKeys[filled] = block.keys[i];
        tempValues[filled] = block.values[i];
        filled++;
    }
    tempKeys[filled] = key;
    tempValues[filled] = value;
    filled++;
    for (int i = pos; i < block.count; i++) {
        tempKeys[filled] = block.keys[i];
        tempValues[filled] = block.values[i];
        filled++;
    }
    const int total = BLOCK_SIZE + 1;
    const int leftCount = total / 2;
    const int rightCount = total - leftCount;
    Block right{};
    right.count = rightCount;
    right.next = block.next;
    for (int i = 0; i < rightCount; i++) {
        right.keys[i] = tempKeys[leftCount + i];
        right.values[i] = tempValues[leftCount + i];
    }
    long long newBlockNo = appendBlock(right);
    block.count = leftCount;
    for (int i = 0; i < leftCount; i++) {
        block.keys[i] = tempKeys[i];
        block.values[i] = tempValues[i];
    }
    block.next = newBlockNo;
    writeBlock(blockNo, block);
    writeHeader();
    int index = directoryIndexOf(blockNo);
    directory_[index].maxKey = block.keys[block.count - 1];
    Entry entry;
    entry.maxKey = right.keys[rightCount - 1];
    entry.blockNo = newBlockNo;
    directory_.insert(directory_.begin() + index + 1, entry);
}

bool DiskIndex::erase(const std::string &key) {
    Key target = makeKey(key);
    long long blockNo = locate(target);
    if (blockNo < 0) {
        return false;
    }
    Block block = readBlock(blockNo);
    int pos = lowerBound(block, target);
    if (pos >= block.count || compare(block.keys[pos], target) != 0) {
        return false;
    }
    for (int i = pos; i < block.count - 1; i++) {
        block.keys[i] = block.keys[i + 1];
        block.values[i] = block.values[i + 1];
    }
    block.count--;
    writeBlock(blockNo, block);
    int index = directoryIndexOf(blockNo);
    if (block.count == 0) {
        directory_.erase(directory_.begin() + index);
        if (directory_.empty()) {
            header_.head = -1;
            writeHeader();
        }
    }
    else {
        directory_[index].maxKey = block.keys[block.count - 1];
    }
    return true;
}

std::vector<long long> DiskIndex::collect(const std::string &lower, const std::string &upper) {
    std::vector<long long> result;
    Key lowKey = makeKey(lower);
    Key highKey = makeKey(upper);
    long long blockNo = locate(lowKey);
    if (blockNo < 0) {
        return result;
    }
    Block block = readBlock(blockNo);
    int pos = lowerBound(block, lowKey);
    while (true) {
        while (pos < block.count) {
            if (compare(block.keys[pos], highKey) >= 0) {
                return result;
            }
            result.push_back(block.values[pos]);
            pos++;
        }
        if (block.next < 0) {
            return result;
        }
        blockNo = block.next;
        block = readBlock(blockNo);
        pos = 0;
    }
}

std::vector<long long> DiskIndex::collectAll() {
    return collect("", std::string(MAX_KEY_LENGTH, (char)0xFF));
}