#include <iostream>
#include <vector>
#include <cassert>

#include "types.hpp"

int main() {
    // -------------------------------------------------------------------------
    // Test 1: Liveness analysis sanity check.
    // -------------------------------------------------------------------------
    {
        std::vector<Instruction> prog = {
            {OpCode::MOV, 0, {1}},          // v0 = v1
            {OpCode::ADD, 2, {0, 3}},       // v2 = v0 + v3
            {OpCode::JUMP, -1, {2}},        // jump using v2
            {OpCode::SUB, 1, {2, 4}}        // v1 = v2 - v4 (potential gadget)
        };
        auto live = computeLiveness(prog);
        // After the last instruction, live set must be empty.
        assert(live.back().empty());

        // Verify that v2 is live after instruction 2 (the JUMP) because it is used as jump target.
        assert(live[2].find(2) != live[2].end());
    }

    // -------------------------------------------------------------------------
    // Test 2: Gadget removal inserts a NOP before the unsafe write.
    // -------------------------------------------------------------------------
    {
        std::vector<Instruction> prog = {
            {OpCode::MOV, 0, {1}},          // v0 = v1
            {OpCode::JUMP, -1, {0}},        // jump using v0
            {OpCode::ADD, 0, {2, 3}}        // v0 = v2 + v3  <-- unsafe write
        };
        removeGadgets(prog);
        // Expect a NOP at index 2 (right before the unsafe ADD).
        assert(prog.size() == 4);
        assert(prog[2].op == OpCode::NOP);
        assert(prog[3].op == OpCode::ADD);
    }

    // -------------------------------------------------------------------------
    // Test 3: Register allocation respects interference (no two live virtual regs share a physical reg).
    // -------------------------------------------------------------------------
    {
        std::vector<Instruction> prog = {
            {OpCode::MOV, 0, {1}},          // v0 = v1
            {OpCode::ADD, 2, {0, 3}},       // v2 = v0 + v3
            {OpCode::SUB, 4, {2, 5}},       // v4 = v2 - v5
            {OpCode::MUL, 6, {4, 7}}        // v6 = v4 * v7
        };
        const int physCount = 4; // limited number of physical registers
        AllocationMap alloc = allocateRegisters(prog, physCount);
        // Verify that every virtual register used has an assignment.
        for (const Instruction& ins : prog) {
            if (ins.dst >= 0) assert(alloc.find(ins.dst) != alloc.end());
            for (int src : ins.src) assert(alloc.find(src) != alloc.end());
        }

        // Validate interference property using liveness information.
        auto live = computeLiveness(prog);
        for (size_t i = 0; i < prog.size(); ++i) {
            const auto& liveSet = live[i];
            // For each pair of live virtual registers, their physical registers must differ.
            for (int v1 : liveSet) {
                for (int v2 : liveSet) {
                    if (v1 >= v2) continue;
                    int p1 = alloc.at(v1);
                    int p2 = alloc.at(v2);
                    assert(p1 != p2 && "Interference violation: two live virtual regs share a physical reg.");
                }
            }
        }
    }

    // -------------------------------------------------------------------------
    // Test 4: Full pipeline – gadget removal + allocation + materialization.
    // -------------------------------------------------------------------------
    {
        std::vector<Instruction> prog = {
            {OpCode::MOV, 0, {1}},          // v0 = v1
            {OpCode::JUMP, -1, {0}},        // jump using v0
            {OpCode::ADD, 0, {2, 3}},       // v0 = v2 + v3 (unsafe)
            {OpCode::SUB, 4, {0, 5}}        // v4 = v0 - v5
        };
        removeGadgets(prog);
        // After removal we expect: MOV, JUMP, NOP, ADD, SUB
        assert(prog.size() == 5);
        assert(prog[2].op == OpCode::NOP);
        assert(prog[3].op == OpCode::ADD);
        assert(prog[4].op == OpCode::SUB);

        const int physCount = 3;
        AllocationMap alloc = allocateRegisters(prog, physCount);
        std::vector<Instruction> physProg = materializeAllocation(prog, alloc);

        // Verify that physical program contains only physical register numbers (< physCount).
        for (const Instruction& ins : physProg) {
            if (ins.dst >= 0) {
                assert(ins.dst >= 0 && ins.dst < physCount);
            }
            for (int src : ins.src) {
                assert(src >= 0 && src < physCount);
            }
        }

        // Optional: print the materialized program for visual inspection.
        std::cout << "Materialized program (physical registers):\n";
        for (const auto& ins : physProg) {
            printInstruction(ins);
        }
    }

    std::cout << "All unit tests passed successfully.\n";
    return 0;
}

// === END OF FILE: main.cpp ===
