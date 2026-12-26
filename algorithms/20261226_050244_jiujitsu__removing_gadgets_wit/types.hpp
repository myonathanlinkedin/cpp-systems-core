#include <map>
#include <set>

#pragma once

#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <algorithm>
#include <cassert>
#include <iostream>

// Simple opcode set for demonstration purposes.
enum class OpCode {
    NOP,
    MOV,   // dst = src[0]
    ADD,   // dst = src[0] + src[1]
    SUB,   // dst = src[0] - src[1]
    MUL,   // dst = src[0] * src[1]
    DIV,   // dst = src[0] / src[1]
    JUMP,  // unconditional jump using src[0] as target register
    CALL,
    RET
};

// Representation of a single instruction in the intermediate representation.
struct Instruction {
    OpCode op = OpCode::NOP;
    int dst = -1;                     // Destination virtual register (-1 if none)
    std::vector<int> src;            // Source virtual registers (empty if none)

    // Convenience constructors
    Instruction() = default;
    Instruction(OpCode o, int d, std::vector<int> s) : op(o), dst(d), src(std::move(s)) {};
};

// Result of register allocation: mapping from virtual register id to physical register id.
using AllocationMap = std::unordered_map<int, int>;

// -----------------------------------------------------------------------------
// Function declarations (implemented in engine.cpp)
// -----------------------------------------------------------------------------

// Compute live‑out sets for each program point.
// Returns a vector where liveAfter[i] is the set of virtual registers live *after* instruction i.
std::vector<std::unordered_set<int>> computeLiveness(const std::vector<Instruction>& prog);

// Greedy graph‑coloring register allocator.
// physCount = number of available physical registers.
// Returns a map virtual→physical. Throws assert if allocation fails.
AllocationMap allocateRegisters(const std::vector<Instruction>& prog, int physCount);

// Scan the program and insert NOPs to break unsafe “gadgets”.
// A gadget is defined here as a write to a register that has already been used
// as a jump target without an intervening clear. The function mutates the program.
void removeGadgets(std::vector<Instruction>& prog);

// Apply a previously computed allocation to a program, producing a new program
// where virtual registers are replaced by their physical counterparts.
std::vector<Instruction> materializeAllocation(const std::vector<Instruction>& prog,
                                               const AllocationMap& alloc);

// Helper to pretty‑print an instruction (used only in debugging / demo).
inline void printInstruction(const Instruction& ins) {
    std::cout << "Op: ";
    switch (ins.op) {
        case OpCode::NOP:   std::cout << "NOP"; break;
        case OpCode::MOV:   std::cout << "MOV"; break;
        case OpCode::ADD:   std::cout << "ADD"; break;
        case OpCode::SUB:   std::cout << "SUB"; break;
        case OpCode::MUL:   std::cout << "MUL"; break;
        case OpCode::DIV:   std::cout << "DIV"; break;
        case OpCode::JUMP:  std::cout << "JUMP"; break;
        case OpCode::CALL:  std::cout << "CALL"; break;
        case OpCode::RET:   std::cout << "RET"; break;
    }
    if (ins.dst >= 0) std::cout << "  dst=v" << ins.dst;
    if (!ins.src.empty()) {
        std::cout << "  src={";
        for (size_t i = 0; i < ins.src.size(); ++i) {
            std::cout << "v" << ins.src[i];
            if (i + 1 < ins.src.size()) std::cout << ",";
        }
        std::cout << '}';
    }
    std::cout << '\n';
}

// === END OF FILE: types.hpp ===
