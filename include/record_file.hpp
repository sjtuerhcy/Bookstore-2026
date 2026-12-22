#pragma once

#include"lru_cache.hpp"

#include <fstream>
#include <string>

template <class Record>
class RecordFile {
public:
    explicit RecordFile(const std::string &fileName) {
        file_.open(fileName, std::ios::in | std::ios::out | std::ios::binary);
        if (!file_) {
            file_.open(fileName, std::ios::in | std::ios::out | std::ios::binary | std::ios::trunc);
        }
    }
    long long append(const Record &record) {
        file_.seekp(0, std::ios::end);
        long long id = file_.tellp() / sizeof(Record);
        file_.write(reinterpret_cast<const char *>(&record), sizeof(record));
        return id;
    }
    Record read(long long id) {
        const Record* p = recordCache_.get(id);
        if (p != nullptr) {
            return *p;
        }
        file_.seekg(id * sizeof(Record));
        Record record;
        file_.read(reinterpret_cast<char *>(&record), sizeof(Record));
        recordCache_.put(id, record);
        return record;
    }
    void write(long long id, const Record &record) {
        file_.seekp(id * sizeof(Record));
        file_.write(reinterpret_cast<const char *>(&record), sizeof(Record));
        recordCache_.updateIfPresent(id, record);
    }
    long long count() {
        file_.seekg(0, std::ios::end);
        return file_.tellg() / sizeof(Record);
    }
private:
    std::fstream file_;
    LRUCache<long long, Record> recordCache_{256};
};
