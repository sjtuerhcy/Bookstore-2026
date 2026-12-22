#pragma once

#include<list>
#include<utility>
#include<unordered_map>

template<class Key, class Value>
class LRUCache {
public:
    explicit LRUCache(int capacity) : capacity_(capacity) {}
    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;
    const Value* get(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) {
            return nullptr;
        }
        lru_.splice(lru_.begin(), lru_, it->second);
        return &it->second->second;
    }
    bool updateIfPresent(const Key& key, const Value& value) {
        auto it = index_.find(key);
        if (it == index_.end()) {
            return false;
        }
        it->second->second = value;
        lru_.splice(lru_.begin(), lru_, it->second);
        return true;
    }
    void put(const Key& key, const Value& value) {
        if (capacity_ <= 0) return;
        if (updateIfPresent(key, value)) {
            return;
        }
        lru_.emplace_front(key, value);
        index_.emplace(key, lru_.begin());
        if (lru_.size() > capacity_) {
            index_.erase(lru_.back().first);
            lru_.pop_back();
        }
    }
    void erase(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) {
            return;
        }
        lru_.erase(it->second);
        index_.erase(it);
    }
    void clear() {
        index_.clear();
        lru_.clear();
    }
    int size() const {
        return lru_.size();
    }
private:
    int capacity_;
    std::list<std::pair<Key, Value>> lru_;
    std::unordered_map<Key,typename std::list<std::pair<Key, Value>>::iterator> index_;
};