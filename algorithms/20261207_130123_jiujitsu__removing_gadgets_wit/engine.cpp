#include <vector>
#include <cassert>

#include "types.hpp"
#include <unordered_map>
#include <set>

// ---------------------------------------------------------------------------
// Register allocation
// ---------------------------------------------------------------------------
// A very small, deterministic linear‑scan allocator. It assigns a physical
// register to each virtual register the first time the virtual register is
// encountered. If the number of distinct virtual registers exceeds the
// available physical registers, allocation fails (spill is not implemented).
// This deterministic behaviour is sufficient for unit‑testing the core idea
// of “safe” allocation.
//
// Parameters:
//   program      – sequence of instructions to analyse.
//   physCount    – number of physical registers available (>=1).
// Returns:
//   AllocationResult containing a mapping from virtual to physical registers.
AllocationResult allocateRegisters(const std::vector<Instruction>& program,
                                   std::size_t physCount) {
    AllocationResult result;
    if (physCount == 0) {
        result.success = false;
        return result;
    }

    // Determine the highest virtual register index used.
    int maxVirtual = -1;
    for (const auto& ins : program) {
        if (ins.dst > maxVirtual) maxVirtual = ins.dst;
        if (ins.src > maxVirtual) maxVirtual = ins.src;
    }
    if (maxVirtual < 0) {
        // Empty program – trivially succeed.
        result.physMap.clear();
        result.success = true;
        return result;
    }

    result.physMap.assign(static_cast<std::size_t>(maxVirtual) + 1, -1);
    std::size_t nextFree = 0; // next free physical register index

    // Linear scan over the program; allocate on first encounter.
    for (const auto& ins : program) {
        // Helper lambda to allocate a single virtual register if needed.
        auto allocateIfNeeded = [&](int v) {
            if (v < 0) return; // ignore sentinel values
            if (result.physMap[static_cast<std::size_t>(v)] == -1) {
                if (nextFree >= physCount) {
                    // Not enough physical registers.
                    result.success = false;
                    return;
                }
                result.physMap[static_cast<std::size_t>(v)] = static_cast<int>(nextFree);
                ++nextFree;
            }
        };
        allocateIfNeeded(ins.dst);
        allocateIfNeeded(ins.src);
        if (!result.success) break;
    }

    // If we never hit the failure case, allocation succeeded.
    if (result.success == false && nextFree <= physCount) {
        result.success = true;
    }
    return result;
}

// ---------------------------------------------------------------------------
// Gadget removal
// ---------------------------------------------------------------------------
// A "gadget" is defined for this demonstration as any of the following
// patterns:
//
//   1. Redundant move: MOV rX, rX
//   2. Inverse move pair: MOV rA, rB ; MOV rB, rA (adjacent)
//   3. NOP instructions (they are harmless but removed for compactness)
//
// The function scans the instruction vector and removes all occurrences,
// preserving the relative order of the remaining instructions.
//
// Parameters:
//   program – mutable reference to the instruction list.
// Returns:
//   Number of instructions removed (useful for testing).
std::size_t removeGadgets(std::vector<Instruction>& program) {
    if (program.empty()) return 0;
    std::vector<Instruction> cleaned;
    cleaned.reserve(program.size());

    std::size_t removed = 0;
    for (std::size_t i = 0; i < program.size(); ++i) {
        const Instruction& cur = program[i];

        // Rule 1: discard NOP.
        if (cur.op == OpCode::NOP) {
            ++removed;
            continue;
        }

        // Rule 2: discard redundant MOV rX, rX.
        if (cur.op == OpCode::MOV && cur.dst == cur.src) {
            ++removed;
            continue;
        }

        // Rule 3: detect inverse move pair.
        if (cur.op == OpCode::MOV && i + 1 < program.size()) {
            const Instruction& nxt = program[i + 1];
            if (nxt.op == OpCode::MOV && cur.dst == nxt.src && cur.src == nxt.dst) {
                // Both instructions are removed.
                removed += 2;
                ++i; // skip next instruction as well
                continue;
            }
        }

        // No gadget detected – keep the instruction.
        cleaned.push_back(cur);
    }

    program.swap(cleaned);
    return removed;
}

// ---------------------------------------------------------------------------
// Utility: translate a program using the allocation result.
// ---------------------------------------------------------------------------
// Produces a new vector where each virtual register is replaced by its
// allocated physical register. If a virtual register was not allocated
// (value -1), the function throws an assertion failure – this should never
// happen for a successful allocation.
std::vector<Instruction> materializeProgram(const std::vector<Instruction>& program,
                                            const AllocationResult& alloc) {
    std::vector<Instruction> out;
    out.reserve(program.size());

    for (const auto& ins : program) {
        Instruction copy = ins;
        if (copy.dst >= 0) {
            assert(static_cast<std::size_t>(copy.dst) < alloc.physMap.size());
            copy.dst = alloc.physMap[static_cast<std::size_t>(copy.dst)];
            assert(copy.dst != -1 && "Unallocated virtual register used");
        }
        if (copy.src >= 0) {
            assert(static_cast<std::size_t>(copy.src) < alloc.physMap.size());
            copy.src = alloc.physMap[static_cast<std::size_t>(copy.src)];
            assert(copy.src != -1 && "Unallocated virtual register used");
        }
        out.push_back(copy);
    }
    return out;
}
