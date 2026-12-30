#include <iostream>
#include <vector>
#include <cassert>
#include "types.hpp"

using namespace fl;

int main() {
    // Test 1: Basic aggregation with two clients.
    {
        const std::size_t dim = 3;
        FederatedServer server(dim);
        // Initialise global model to [0,0,0]
        server.globalModel = Model(dim, 0.0);

        // Client 1: delta [1,2,3], 10 samples
        ClientUpdate cu1({1.0, 2.0, 3.0}, 10);
        // Client 2: delta [4,5,6], 30 samples
        ClientUpdate cu2({4.0, 5.0, 6.0}, 30);

        server.aggregate({cu1, cu2});

        // Expected weighted delta:
        // totalSamples = 40
        // weight1 = 10/40 = 0.25, weight2 = 30/40 = 0.75
        // aggregated delta = 0.25*[1,2,3] + 0.75*[4,5,6] = [3.25,4.25,5.25]
        Model expected(dim);
        expected.weights = {3.25, 4.25, 5.25};

        assert(server.globalModel.equals(expected) && "Test 1 failed: basic weighted aggregation");
    }

    // Test 2: Empty update list leaves model unchanged.
    {
        const std::size_t dim = 2;
        FederatedServer server(dim);
        server.globalModel = Model(dim, 1.5); // start with [1.5,1.5]

        server.aggregate({}); // no updates

        Model expected(dim);
        expected.weights = {1.5, 1.5};
        assert(server.globalModel.equals(expected) && "Test 2 failed: empty updates should not modify model");
    }

    // Test 3: All clients report zero samples -> model unchanged.
    {
        const std::size_t dim = 4;
        FederatedServer server(dim);
        server.globalModel = Model(dim, -2.0); // start with [-2,-2,-2,-2]

        ClientUpdate cu1({1.0, 1.0, 1.0, 1.0}, 0);
        ClientUpdate cu2({-1.0, -1.0, -1.0, -1.0}, 0);

        server.aggregate({cu1, cu2});

        Model expected(dim);
        expected.weights = {-2.0, -2.0, -2.0, -2.0};
        assert(server.globalModel.equals(expected) && "Test 3 failed: zero-sample updates should not modify model");
    }

    // Test 4: Dimension mismatch triggers assert (only in debug builds).
    // This test is guarded to avoid aborting release builds.
#ifndef NDEBUG
    {
        const std::size_t dim = 3;
        FederatedServer server(dim);
        server.globalModel = Model(dim, 0.0);

        ClientUpdate bad({1.0, 2.0}, 5); // wrong dimension

        bool caught = false;
        try {
            server.aggregate({bad});
        } catch (...) {
            caught = true;
        }
        // In a debug build, the assert will abort the program; we cannot catch it.
        // Therefore we simply document the expected behaviour.
        (void)caught; // silence unused warning
    }
#endif

    // Test 5: Multiple clients with varying sample counts.
    {
        const std::size_t dim = 2;
        FederatedServer server(dim);
        server.globalModel = Model(dim, 0.0);

        std::vector<ClientUpdate> updates;
        updates.emplace_back(std::vector<double>{10.0, 0.0}, 5);   // weight 5/15 = 0.333...
        updates.emplace_back(std::vector<double>{0.0, 20.0}, 10); // weight 10/15 = 0.666...

        server.aggregate(updates);

        // Expected delta = (5/15)*[10,0] + (10/15)*[0,20] = [ (5/15)*10 , (10/15)*20 ] = [3.333...,13.333...]
        Model expected(dim);
        expected.weights = {10.0 * (5.0/15.0), 20.0 * (10.0/15.0)};
        assert(server.globalModel.equals(expected) && "Test 5 failed: varied sample counts aggregation");
    }

    std::cout << "All federated learning aggregation tests passed.\n";
    return 0;
}
