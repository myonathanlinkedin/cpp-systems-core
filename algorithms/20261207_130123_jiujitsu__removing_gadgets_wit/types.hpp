#pragma once

#include <vector>
#include <cstddef>
#include <algorithm>
#include <iostream>

// Simple representation of a JIT instruction for register allocation.
enum class OpCode {
    NOP,    // No operation
    MOV,    // Move src -> dst
    ADD,    // dst = dst + src
    SUB     // dst = dst - src
};

// Human‑readable output for debugging.
inline std::ostream& operator<<(std::ostream& os, OpCode op) {
    switch (op) {
        case OpCode::NOP: os << "NOP"; break;
        case OpCode::MOV: os << "MOV"; break;
        case OpCode::ADD: os << "ADD"; break;
        case OpCode::SUB: os << "SUB"; break;
    }
    return os;
}

// An instruction operates on two virtual registers.
// For NOP the fields are ignored.
struct Instruction {
    OpCode op{OpCode::NOP};
    int dst{-1};   // destination virtual register
    int src{-1};   // source virtual register

    Instruction() = default;
    Instruction(OpCode o, int d, int s) : op(o), dst(d), src(s) {}
};

// Result of a register allocation pass.
// `physMap[v]` gives the physical register assigned to virtual register v.
// -1 denotes that the virtual register could not be allocated (spill).
struct AllocationResult {
    std::vector<int> physMap;   // size = number of virtual registers
    bool success{false};
};

// Helper to print an instruction (useful for debugging).
inline std::ostream& operator<<(std::ostream& os, const Instruction& ins) {
    os << ins.op << " r" << ins.dst << ", r" << ins.src;
    return os;
}
