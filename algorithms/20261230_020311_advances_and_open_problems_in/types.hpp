#include <cmath>

#pragma once

#include <vector>
#include <cstddef>
#include <algorithm>
#include <numeric>
#include <cassert>

namespace fl {

// Simple model representation: a dense vector of weights.
struct Model {
    std::vector<double> weights;

    Model() = default;
    explicit Model(std::size_t dim, double init = 0.0) : weights(dim, init) {};

    // Utility to compare two models within a tolerance.
    bool equals(const Model& other, double eps = 1e-9) const {
        if (weights.size() != other.weights.size()) return false;
        for (std::size_t i = 0; i < weights.size(); ++i) {
            if (std::abs(weights[i] - other.weights[i]) > eps) return false;
        }
        return true;
    }
};

// Represents a client's local update (delta) and the number of samples it was trained on.
struct ClientUpdate {
    std::vector<double> delta;   // Same dimension as Model::weights
    std::size_t sampleCount;     // Number of training samples on the client

    ClientUpdate() = default;
    ClientUpdate(std::vector<double> d, std::size_t n)
        : delta(std::move(d)), sampleCount(n) {};

    // Helper to create a zero delta of given dimension.
    static ClientUpdate zero(std::size_t dim) {
        return ClientUpdate(std::vector<double>(dim, 0.0), 0);
    }
};

// Core server that performs federated aggregation (FedAvg).
class FederatedServer {
public:
    Model globalModel;

    FederatedServer() = default;
    explicit FederatedServer(std::size_t dim) : globalModel(dim) {};

    // Perform weighted averaging of client updates and apply to the global model.
    // Preconditions:
    //   - All updates have the same dimension as globalModel.weights.
    //   - At least one update has a positive sampleCount, otherwise the model is unchanged.
    void aggregate(const std::vector<ClientUpdate>& updates);
};

} // namespace fl
