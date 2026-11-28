#include <vector>
#include <string>
#include <random>
#include <utility>

#include "core.hpp"

template<typename Key, typename Value>
SkipList<Key, Value>::SkipList(int maxLevel, double probability)
    : maxLevel_(maxLevel), probability_(probability), level_(1), gen_(42) {
    header_ = std::make_shared<Node>(Key{}, Value{}, maxLevel_);
}

template<typename Key, typename Value>
int SkipList<Key, Value>::randomLevel() {
    int lvl = 1;
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    while (dist(gen_) < probability_ && lvl < maxLevel_) {
        ++lvl;
    }
    return lvl;
}

template<typename Key, typename Value>
void SkipList<Key, Value>::insert(const Key& key, const Value& value) {
    std::vector<NodePtr> update(maxLevel_, nullptr);
    NodePtr x = header_;
    for (int i = level_ - 1; i >= 0; --i) {
        while (x->forward[i] && x->forward[i]->key < key) {
            x = x->forward[i];
        }
        update[i] = x;
    }
    x = x->forward[0];
    if (x && x->key == key) {
        x->value = value;
        return;
    }
    int lvl = randomLevel();
    if (lvl > level_) {
        for (int i = level_; i < lvl; ++i) {
            update[i] = header_;
        }
        level_ = lvl;
    }
    NodePtr newNode = std::make_shared<Node>(key, value, lvl);
    for (int i = 0; i < lvl; ++i) {
        newNode->forward[i] = update[i]->forward[i];
        update[i]->forward[i] = newNode;
    }
}

template<typename Key, typename Value>
bool SkipList<Key, Value>::find(const Key& key, Value& value) const {
    NodePtr x = header_;
    for (int i = level_ - 1; i >= 0; --i) {
        while (x->forward[i] && x->forward[i]->key < key) {
            x = x->forward[i];
        }
    }
    x = x->forward[0];
    if (x && x->key == key) {
        value = x->value;
        return true;
    }
    return false;
}

template<typename Key, typename Value>
bool SkipList<Key, Value>::erase(const Key& key) {
    std::vector<NodePtr> update(maxLevel_, nullptr);
    NodePtr x = header_;
    for (int i = level_ - 1; i >= 0; --i) {
        while (x->forward[i] && x->forward[i]->key < key) {
            x = x->forward[i];
        }
        update[i] = x;
    }
    x = x->forward[0];
    if (!x || x->key != key) {
        return false;
    }
    for (int i = 0; i < level_; ++i) {
        if (update[i]->forward[i] != x) break;
        update[i]->forward[i] = x->forward[i];
    }
    while (level_ > 1 && !header_->forward[level_ - 1]) {
        --level_;
    }
    return true;
}

template<typename Key, typename Value>
std::vector<std::pair<Key, Value>> SkipList<Key, Value>::range(const Key& low, const Key& high) const {
    std::vector<std::pair<Key, Value>> result;
    NodePtr x = header_;
    for (int i = level_ - 1; i >= 0; --i) {
        while (x->forward[i] && x->forward[i]->key < low) {
            x = x->forward[i];
        }
    }
    x = x->forward[0];
    while (x && x->key <= high) {
        result.emplace_back(x->key, x->value);
        x = x->forward[0];
    }
    return result;
}

// Explicit instantiation for the types used in tests
template class SkipList<int, std::string>;
