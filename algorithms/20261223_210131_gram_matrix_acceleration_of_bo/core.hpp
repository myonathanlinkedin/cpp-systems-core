#pragma once
#include <vector>
#include "types.hpp"

BoostResult boost_temporal_response(const std::vector<std::vector<double>>& X,
                                    const std::vector<double>& y,
                                    int n_iters,
                                    double learning_rate);

std::vector<std::vector<double>> compute_gram(const std::vector<std::vector<double>>& X);
