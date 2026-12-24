#pragma once

#include <string>

namespace lsm {

struct TestItem {
    int id;
    std::string payload;

    TestItem() = default;
    TestItem(int i, const std::string& p) : id(i), payload(p) {};
    bool operator==(const TestItem& other) const {
        return id == other.id && payload == other.payload;
    }
};

} // namespace lsm
