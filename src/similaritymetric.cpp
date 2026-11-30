#include "similaritymetric.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <stdexcept>

double EuclideanDist::compute(const vec& a, const vec& b) const {
    if (a.empty() || a.size() != b.size()) {
        throw std::invalid_argument("Vectors must be non-empty and of equal dimension");
    }

    double sum = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        double diff = a[i] - b[i];
        sum += diff * diff;
    }
    return std::sqrt(sum);
}

double CosineSim::compute(const vec& a, const vec& b) const {
    if (a.empty() || a.size() != b.size()) {
        throw std::invalid_argument("Vectors must be non-empty and of equal dimension");
    }

    double sum_sq_a = 0.0, sum_sq_b = 0.0, dotprod = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        sum_sq_a += a[i] * a[i];
        sum_sq_b += b[i] * b[i];
        dotprod += a[i] * b[i];
    }

    double denom = std::sqrt(sum_sq_a) * std::sqrt(sum_sq_b);
    if (denom == 0.0) {
        throw std::invalid_argument("Cosine distance is undefined for zero vectors");
    }

    return 1.0 - (dotprod / denom);
}

double DotProd::compute(const vec& a, const vec& b) const {
    if (a.empty() || a.size() != b.size()) {
        throw std::invalid_argument("Vectors must be non-empty and of equal dimension");
    }

    double dotprod = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        dotprod += a[i] * b[i];
    }
    return -dotprod;
}

std::unique_ptr<SimilarityMetric> CreateDistanceMetric::StringToMetric(const std::string& name) {
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (lower == "l2" || lower == "euclidean") {
        return std::make_unique<EuclideanDist>();
    }
    if (lower == "cosine") {
        return std::make_unique<CosineSim>();
    }
    if (lower == "dot") {
        return std::make_unique<DotProd>();
    }

    throw std::invalid_argument("Unknown similarity metric: " + name);
}