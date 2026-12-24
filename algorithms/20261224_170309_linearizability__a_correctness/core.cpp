#include <vector>
#include <map>
#include <set>

#include "core.hpp"
#include <stack>
#include <unordered_map>
#include <algorithm>
#include <cassert>

// Internal representation of a completed operation (pair of invoke/response)
struct CompletedOp {
    Method method;
    int arg;        // For Push: the value pushed; for Pop: ignored
    int ret;        // For Pop: the value returned; for Push: ignored
    int invoke_idx; // Position of invoke in the original history
    int resp_idx;   // Position of response in the original history
};

// Helper to build completed operations and precedence edges
static void preprocess(const std::vector<Operation>& hist,
                       std::vector<CompletedOp>& ops,
                       std::vector<std::vector<int>>& precedes) {
    std::unordered_map<int, CompletedOp> temp; // op_id -> partial info
    for (size_t i = 0; i < hist.size(); ++i) {
        const Operation& o = hist[i];
        if (o.kind == OpKind::Invoke) {
            CompletedOp co{};
            co.method = o.method;
            co.arg = o.value;
            co.invoke_idx = static_cast<int>(i);
            // ret and resp_idx will be filled later
            temp[o.op_id] = co;
        } else { // Response
            auto it = temp.find(o.op_id);
            assert(it != temp.end() && "Response without matching invoke");
            it->second.ret = o.value;
            it->second.resp_idx = static_cast<int>(i);
            ops.push_back(it->second);
            temp.erase(it);
        }
    }
    // Build precedence matrix: edge A->B if resp(A) < invoke(B)
    int n = static_cast<int>(ops.size());
    precedes.assign(n, std::vector<int>(n, 0));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (ops[i].resp_idx < ops[j].invoke_idx) {
                precedes[i][j] = 1;
            }
        }
    }
}

// Recursive backtracking to explore topological orders respecting precedence
static bool backtrack(const std::vector<CompletedOp>& ops,
                      const std::vector<std::vector<int>>& precedes,
                      std::vector<bool>& placed,
                      std::stack<int>& stk,
                      std::vector<int>& order,
                      int placed_cnt) {
    int n = static_cast<int>(ops.size());
    if (placed_cnt == n) {
        // Simulate sequential execution according to 'order'
        std::stack<int> model;
        for (int idx : order) {
            const CompletedOp& op = ops[idx];
            if (op.method == Method::Push) {
                model.push(op.arg);
            } else { // Pop
                int expected = model.empty() ? -1 : model.top();
                if (!model.empty()) model.pop();
                if (expected != op.ret) return false;
            }
        }
        return true;
    }

    // Find all ops that are not placed yet and whose predecessors are already placed
    for (int i = 0; i < n; ++i) {
        if (placed[i]) continue;
        bool ready = true;
        for (int j = 0; j < n; ++j) {
            if (precedes[j][i] && !placed[j]) {
                ready = false;
                break;
            }
        }
        if (!ready) continue;

        // Choose i
        placed[i] = true;
        order.push_back(i);
        if (backtrack(ops, precedes, placed, stk, order, placed_cnt + 1))
            return true;
        order.pop_back();
        placed[i] = false;
    }
    return false;
}

bool isLinearizable(const std::vector<Operation>& history) {
    if (history.empty()) return true;
    std::vector<CompletedOp> ops;
    std::vector<std::vector<int>> precedes;
    preprocess(history, ops, precedes);
    int n = static_cast<int>(ops.size());
    std::vector<bool> placed(n, false);
    std::stack<int> dummy; // not used but kept for signature compatibility
    std::vector<int> order;
    return backtrack(ops, precedes, placed, dummy, order, 0);
}
