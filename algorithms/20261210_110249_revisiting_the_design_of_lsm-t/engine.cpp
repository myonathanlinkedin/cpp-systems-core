#include <string>
#include <map>
#include <set>

#include "types.hpp"

#include <fstream>
#include <algorithm>
#include <cassert>

namespace lsm {

LSMTree::LSMTree(std::size_t memtable_limit, std::size_t max_runs)
    : memtable_limit_(memtable_limit),
      max_runs_(max_runs),
      run_counter_(0) {
    assert(memtable_limit_ > 0);
    assert(max_runs_ > 0);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------
void LSMTree::put(uint64_t key, const std::string& value) {
    memtable_[key] = value;
    if (memtable_.size() >= memtable_limit_) {
        flush();
    }
}

void LSMTree::del(uint64_t key) {
    memtable_[key] = std::nullopt; // tombstone
    if (memtable_.size() >= memtable_limit_) {
        flush();
    }
}

std::optional<std::string> LSMTree::get(uint64_t key) {
    // Check mutable memtable first.
    auto it_mem = memtable_.find(key);
    if (it_mem != memtable_.end()) {
        if (it_mem->second.has_value()) {
            return it_mem->second.value();
        }
        // Tombstone present – key is logically deleted.
        return std::nullopt;
    }

    // Search immutable runs from newest to oldest.
    for (auto run_it = runs_.rbegin(); run_it != runs_.rend(); ++run_it) {
        auto it = run_it->find(key);
        if (it != run_it->end()) {
            return it->second;
        }
    }
    return std::nullopt;
}

void LSMTree::flush() {
    if (memtable_.empty()) {
        return;
    }

    // New run that will contain all live entries from the memtable.
    std::map<uint64_t, std::string> new_run;

    for (const auto& entry : memtable_) {
        if (entry.second.has_value()) {
            new_run.emplace(entry.first, entry.second.value());
        } else {
            // Tombstone: remove the key from all existing runs.
            for (auto& run : runs_) {
                run.erase(entry.first);
            }
        }
    }

    // Persist the new run (simulated).
    persist_run(new_run);
    runs_.push_back(std::move(new_run));
    memtable_.clear();

    // Possibly trigger compaction.
    maybe_compact();
}

void LSMTree::maybe_compact() {
    if (runs_.size() > max_runs_) {
        compact_runs();
    }
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------
void LSMTree::persist_run(const std::map<uint64_t, std::string>& run) {
    // Simulate persistence by writing a binary file named "run_<counter>.dat".
    // The format is: [entry count][key][value length][value]...
    std::string filename = "run_" + std::to_string(run_counter_) + ".dat";
    ++run_counter_;

    std::ofstream ofs(filename, std::ios::binary | std::ios::trunc);
    if (!ofs) {
        // In a production system we would handle the error robustly.
        // For this reference implementation we simply assert.
        assert(false && "Failed to open run file for writing");
    }

    uint64_t entry_count = static_cast<uint64_t>(run.size());
    ofs.write(reinterpret_cast<const char*>(&entry_count), sizeof(entry_count));

    for (const auto& kv : run) {
        ofs.write(reinterpret_cast<const char*>(&kv.first), sizeof(kv.first));
        uint64_t val_len = static_cast<uint64_t>(kv.second.size());
        ofs.write(reinterpret_cast<const char*>(&val_len), sizeof(val_len));
        ofs.write(kv.second.data(), static_cast<std::streamsize>(val_len));
    }
    ofs.close();
}

void LSMTree::compact_runs() {
    if (runs_.empty()) {
        return;
    }

    // Merge all runs into a single sorted map.
    std::map<uint64_t, std::string> merged;

    // Older runs first; newer runs overwrite older values.
    for (const auto& run : runs_) {
        for (const auto& kv : run) {
            merged[kv.first] = kv.second; // later runs replace earlier ones
        }
    }

    // Replace existing runs with the merged run.
    runs_.clear();
    runs_.push_back(std::move(merged));

    // Persist the compacted run.
    persist_run(runs_.front());
}

} // namespace lsm
