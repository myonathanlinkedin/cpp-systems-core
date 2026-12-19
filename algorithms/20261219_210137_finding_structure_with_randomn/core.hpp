#pragma once
#include "types.hpp"
#include <cstddef>
#include <random>
#include <vector>

Matrix random_projection_approximation(const Matrix& A, std::size_t k, std::mt19937& rng);
Matrix random_matrix(std::size_t rows, std::size_t cols, std::mt19937& rng);
Matrix transpose(const Matrix& M);
Matrix multiply(const Matrix& A, const Matrix& B);
Matrix orthonormal_basis(const Matrix& Y);
Matrix subtract(const Matrix& A, const Matrix& B);
double frobenius_norm(const Matrix& M);
