#pragma once
#include "similaritymetric.hpp"
#include "types.hpp"
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

class VectorIndex {
private:
    const std::size_t dimensions_;
    std::unordered_map<std::string, vec> vectors_;

    void validatevec(const vec& a) const;

public:
    explicit VectorIndex(std::size_t dim);

    std::size_t dimension() const { return dimensions_; }
    std::size_t size() const { return vectors_.size(); }

    void insert(const std::string& id, const vec& a);
    bool remove(const std::string& id);
    void clear();

    std::vector<Searchres> search(const vec& query,
                                  std::size_t k,
                                  const SimilarityMetric& metric,
                                  SearchObserver observer = nullptr) const;
};