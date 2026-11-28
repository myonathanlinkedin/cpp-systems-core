#include <utility>

#pragma once
#include <memory>
#include <vector>
#include <random>
#include <algorithm>
#include <limits>
#include <cassert>
#include <string>

template<typename Key, typename Value>
class SkipList {
public:
    explicit SkipList(int maxLevel = 16, double probability = 0.5);
    ~SkipList() = default;
    void insert(const Key& key, const Value& value);
    bool find(const Key& key, Value& value) const;
    bool erase(const Key& key);
    std::vector<std::pair<Key, Value>> range(const Key& low, const Key& high) const;
private:
    struct Node;
    using NodePtr = std::shared_ptr<Node>;
    struct Node {
        Key key;
        Value value;
        std::vector<NodePtr> forward;
        Node(const Key& k, const Value& v, int level)
            : key(k), value(v), forward(level, nullptr) {};
        Node() = default;
    };
    int maxLevel_;
    double probability_;
    int level_;
    NodePtr header_;
    std::mt19937 gen_;
    int randomLevel();
};
