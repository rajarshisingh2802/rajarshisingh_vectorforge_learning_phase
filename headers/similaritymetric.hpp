#pragma once
#include "types.hpp"
#include <memory>
#include <string>

class SimilarityMetric {
public:
    virtual ~SimilarityMetric() = default;
    virtual double compute(const vec& a, const vec& b) const = 0;
};

class EuclideanDist : public SimilarityMetric {
public:
    double compute(const vec& a, const vec& b) const override;
};

class CosineSim : public SimilarityMetric {
public:
    double compute(const vec& a, const vec& b) const override;
};

class DotProd : public SimilarityMetric {
public:
    double compute(const vec& a, const vec& b) const override;
};

class CreateDistanceMetric {
public:
    static std::unique_ptr<SimilarityMetric> StringToMetric(const std::string& name);
};