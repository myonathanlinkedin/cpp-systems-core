#include <vector>
#include <map>
#include <set>

#include "types.hpp"
#include "engine.cpp"   // bring implementation into this translation unit

#include <iostream>
#include <cassert>

// Helper to build a small demo program.
static std::vector<Instruction> buildDemoProgram() {
    // Program:
    // 0: MOV r0, r1
    // 1: MOV r1, r0          // inverse pair – should be removed
    // 2: ADD r2, r0
    // 3: MOV r3, r3          // redundant – should be removed
    // 4: NOP
    // 5: SUB r2, r1
    // 6: MOV r4, r5
    // 7: MOV r5, r4          // inverse pair – should be removed
    // 8: NOP
    return {
        {OpCode::MOV, 0, 1},
        {OpCode::MOV, 1, 0},
        {OpCode::ADD, 2, 0},
        {OpCode::MOV, 3, 3},
        {OpCode::NOP, -1, -1},
        {OpCode::SUB, 2, 1},
        {OpCode::MOV, 4, 5},
        {OpCode::MOV, 5, 4},
        {OpCode::NOP, -1, -1}
    };
}

// Unit tests for register allocation.
static void testAllocation() {
    std::vector<Instruction> prog = {
        {OpCode::MOV, 0, 1},
        {OpCode::ADD, 2, 0},
        {OpCode::SUB, 3, 2}
    };
    AllocationResult res = allocateRegisters(prog, 4);
    assert(res.success);
    // We have four distinct virtual registers (0..3); with 4 physical registers
    // each should map to a unique physical register 0..3.
    std::set<int> physSet(res.physMap.begin(), res.physMap.end());
    assert(physSet.size() == 4);
    for (int p : res.physMap) {
        assert(p >= 0 && p < 4);
    }

    // Allocation should fail if we request only 3 physical registers.
    AllocationResult failRes = allocateRegisters(prog, 3);
    assert(!failRes.success);
}

// Unit tests for gadget removal.
static void testGadgetRemoval() {
    std::vector<Instruction> prog = buildDemoProgram();
    std::size_t removed = removeGadgets(prog);
    // Expected removals:
    // - inverse pair at 0/1 (2)
    // - redundant MOV at 3 (1)
    // - NOP at 4 (1)
    // - inverse pair at 6/7 (2)
    // - NOP at 8 (1)
    // Total = 7
    assert(removed == 7);
    // Remaining instructions should be:
    // 0: ADD r2, r0
    // 1: SUB r2, r1
    assert(prog.size() == 2);
    assert(prog[0].op == OpCode::ADD && prog[0].dst == 2 && prog[0].src == 0);
    assert(prog[1].op == OpCode::SUB && prog[1].dst == 2 && prog[1].src == 1);
}

// Integration test: allocate after gadget removal.
static void testIntegration() {
    std::vector<Instruction> prog = buildDemoProgram();
    removeGadgets(prog);
    AllocationResult alloc = allocateRegisters(prog, 2);
    // After removal we have only two distinct virtual registers: r0 and r2.
    // With 2 physical registers allocation must succeed.
    assert(alloc.success);
    assert(alloc.physMap.size() >= 3); // we still have entries for r0,r1,r2 (r1 may be unused)
    // Materialise the program and verify that no virtual register remains.
    std::vector<Instruction> concrete = materializeProgram(prog, alloc);
    for (const auto& ins : concrete) {
        assert(ins.dst >= 0 && ins.dst < 2);
        assert(ins.src >= 0 && ins.src < 2);
    }
}

// Demo driver – prints the final concrete program.
static void demoRun() {
    std::vector<Instruction> prog = buildDemoProgram();
    std::cout << "Original program (" << prog.size() << " instr):\n";
    for (const auto& i : prog) std::cout << "  " << i << "\n";

    std::size_t removed = removeGadgets(prog);
    std::cout << "\nRemoved " << removed << " gadget(s). Remaining (" << prog.size() << " instr):\n";
    for (const auto& i : prog) std::cout << "  " << i << "\n";

    AllocationResult alloc = allocateRegisters(prog, 4);
    assert(alloc.success);
    std::vector<Instruction> concrete = materializeProgram(prog, alloc);
    std::cout << "\nConcrete program after safe register allocation:\n";
    for (const auto& i : concrete) std::cout << "  " << i << "\n";
}

int main() {
    testAllocation();
    testGadgetRemoval();
    testIntegration();
    demoRun();
    std::cout << "\nAll tests passed.\n";
    return 0;
}
