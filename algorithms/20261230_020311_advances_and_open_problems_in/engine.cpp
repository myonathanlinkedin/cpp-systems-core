#include <vector>
#include <cassert>

#include "types.hpp"

namespace fl {

void FederatedServer::aggregate(const std::vector<ClientUpdate>& updates) {
    if (updates.empty()) {
        // No updates: nothing to do.
        return;
    }

    const std::size_t dim = globalModel.weights.size();
    // Verify dimensional consistency.
    for (const auto& upd : updates) {
        assert(upd.delta.size() == dim && "ClientUpdate dimension mismatch with global model");
    }

    // Compute total number of samples across all clients.
    std::size_t totalSamples = 0;
    for (const auto& upd : updates) {
        totalSamples += upd.sampleCount;
    }

    if (totalSamples == 0) {
        // All clients report zero samples: model stays unchanged.
        return;
    }

    // Weighted sum of deltas.
    std::vector<double> weightedDelta(dim, 0.0);
    for (const auto& upd : updates) {
        if (upd.sampleCount == 0) continue; // Skip zero-weight contributions.
        const double weight = static_cast<double>(upd.sampleCount) / static_cast<double>(totalSamples);
        for (std::size_t i = 0; i < dim; ++i) {
            weightedDelta[i] += weight * upd.delta[i];
        }
    }

    // Apply aggregated delta to the global model.
    for (std::size_t i = 0; i < dim; ++i) {
        globalModel.weights[i] += weightedDelta[i];
    }
}

} // namespace fl
