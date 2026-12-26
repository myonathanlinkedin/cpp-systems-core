#include <vector>
#include <cassert>
#include <unordered_map>
#include <map>
#include <set>

#include "types.hpp"

std::vector<std::unordered_set<int>> computeLiveness(const std::vector<Instruction>& prog) {
    size_t n = prog.size();
    std::vector<std::unordered_set<int>> liveAfter(n + 1); // liveAfter[n] is empty (after program)

    for (int i = static_cast<int>(n) - 1; i >= 0; --i) {
        // Start from live set after the next instruction.
        std::unordered_set<int> live = liveAfter[i + 1];

        // Remove the register defined by this instruction (if any).
        if (prog[i].dst >= 0) {
            live.erase(prog[i].dst);
        }

        // Add all source registers (they are read here, thus live before).
        for (int srcReg : prog[i].src) {
            if (srcReg >= 0) live.insert(srcReg);
        }

        liveAfter[i] = std::move(live);
    }
    return liveAfter;
}

AllocationMap allocateRegisters(const std::vector<Instruction>& prog, int physCount) {
    assert(physCount > 0 && "At least one physical register required.");

    AllocationMap alloc; // virtual -> physical
    // Track currently live virtual registers for quick lookup.
    std::vector<std::unordered_set<int>> liveAfter = computeLiveness(prog);

    for (size_t i = 0; i < prog.size(); ++i) {
        const Instruction& ins = prog[i];

        // Ensure all source registers have a physical assignment.
        for (int srcReg : ins.src) {
            if (srcReg < 0) continue;
            if (alloc.find(srcReg) == alloc.end()) {
                // Assign a physical register now (no conflict because srcReg is live now).
                std::unordered_set<int> usedPhys;
                // Physical registers used by other live virtual registers.
                for (int liveV : liveAfter[i]) {
                    if (liveV == srcReg) continue; // skip self
                    auto it = alloc.find(liveV);
                    if (it != alloc.end()) usedPhys.insert(it->second);
                }
                // Pick the smallest free physical register.
                int chosen = -1;
                for (int p = 0; p < physCount; ++p) {
                    if (usedPhys.find(p) == usedPhys.end()) {
                        chosen = p;
                        break;
                    }
                }
                assert(chosen != -1 && "Insufficient physical registers for source allocation.");
                alloc[srcReg] = chosen;
            }
        }

        // Allocate destination register (if any) after sources are handled.
        if (ins.dst >= 0) {
            // Determine physical registers currently used by live virtual registers
            // *excluding* the destination (which is about to be overwritten).
            std::unordered_set<int> usedPhys;
            for (int liveV : liveAfter[i]) {
                // liveAfter[i] is the set *after* this instruction; the dst is not live after.
                auto it = alloc.find(liveV);
                if (it != alloc.end()) usedPhys.insert(it->second);
            }
            // Choose a free physical register.
            int chosen = -1;
            for (int p = 0; p < physCount; ++p) {
                if (usedPhys.find(p) == usedPhys.end()) {
                    chosen = p;
                    break;
                }
            }
            assert(chosen != -1 && "Insufficient physical registers for destination allocation.");
            alloc[ins.dst] = chosen;
        }
    }
    return alloc;
}

void removeGadgets(std::vector<Instruction>& prog) {
    std::unordered_set<int> jumpTargets; // registers that have been used as jump targets

    for (size_t i = 0; i < prog.size(); ++i) {
        const Instruction& ins = prog[i];
        if (ins.op == OpCode::JUMP && !ins.src.empty()) {
            // Record the register used as a jump target.
            jumpTargets.insert(ins.src[0]);
            continue;
        }

        // If this instruction writes to a register that is a known jump target,
        // we consider it a potential gadget. Insert a NOP before it to break the chain.
        if (ins.dst >= 0 && jumpTargets.find(ins.dst) != jumpTargets.end()) {
            // Insert NOP directly before the offending instruction.
            Instruction nop;
            nop.op = OpCode::NOP;
            prog.insert(prog.begin() + static_cast<std::ptrdiff_t>(i), nop);
            ++i; // Skip over the inserted NOP.
        }
    }
}

// Produce a new program where each virtual register id is replaced by its physical id.
std::vector<Instruction> materializeAllocation(const std::vector<Instruction>& prog,
                                               const AllocationMap& alloc) {
    std::vector<Instruction> out;
    out.reserve(prog.size());

    for (const Instruction& ins : prog) {
        Instruction copy = ins;
        if (copy.dst >= 0) {
            auto it = alloc.find(copy.dst);
            assert(it != alloc.end() && "Destination register missing in allocation map.");
            copy.dst = it->second;
        }
        for (int& srcReg : copy.src) {
            if (srcReg >= 0) {
                auto it = alloc.find(srcReg);
                assert(it != alloc.end() && "Source register missing in allocation map.");
                srcReg = it->second;
            }
        }
        out.push_back(std::move(copy));
    }
    return out;
}
