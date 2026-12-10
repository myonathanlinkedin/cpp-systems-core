#pragma once

#include <cstdint>
#include <string>
#include <optional>
#include <map>
#include <vector>

namespace lsm {

struct KeyValue {
    uint64_t key;
    std::string value;
};

class LSMTree {
public:
    // Constructs an LSM tree.
    // memtable_limit: maximum number of entries in the mutable memtable before automatic flush.
    // max_runs: maximum number of immutable runs before automatic compaction.
    explicit LSMTree(std::size_t memtable_limit = 4, std::size_t max_runs = 3);

    // Inserts or updates a key with the given value.
    void put(uint64_t key, const std::string& value);

    // Deletes a key (logical deletion using a tombstone).
    void del(uint64_t key);

    // Retrieves the value associated with a key.
    // Returns std::nullopt if the key does not exist or has been deleted.
    std::optional<std::string> get(uint64_t key);

    // Forces a flush of the current memtable to an immutable run.
    void flush();

    // Triggers compaction if the number of runs exceeds the configured threshold.
    void maybe_compact();

private:
    // Internal helper to persist a run to disk (simulated persistent memory).
    void persist_run(const std::map<uint64_t, std::string>& run);

    // Internal helper to merge all existing runs into a single run.
    void compact_runs();

    std::size_t memtable_limit_;
    std::size_t max_runs_;
    std::map<uint64_t, std::optional<std::string>> memtable_;               // mutable component
    std::vector<std::map<uint64_t, std::string>> runs_;                     // immutable sorted runs
    std::size_t run_counter_;                                               // for file naming
};

} // namespace lsm
