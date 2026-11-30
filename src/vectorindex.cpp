#include "vectorindex.hpp"
#include <algorithm>
#include <stdexcept>

VectorIndex::VectorIndex(std::size_t dim) : dimensions_(dim) {
    if (dimensions_ == 0) {
        throw std::invalid_argument("Dimensions must be greater than 0");
    }
}

void VectorIndex::validatevec(const vec& a) const {
    if (a.empty()) {
        throw std::invalid_argument("Vector cannot be empty");
    }
    if (a.size() != dimensions_) {
        throw std::invalid_argument("Vector does not have expected dimensions");
    }
}

void VectorIndex::insert(const std::string& id, const vec& a) {
    if (id.empty()) {
        throw std::invalid_argument("Vector id cannot be empty");
    }
    validatevec(a);
    vectors_[id] = a;
}

bool VectorIndex::remove(const std::string& id) {
    return vectors_.erase(id) > 0;
}

void VectorIndex::clear() {
    vectors_.clear();
}

std::vector<Searchres> VectorIndex::search(const vec& query,
                                           std::size_t k,
                                           const SimilarityMetric& metric,
                                           SearchObserver observer) const {
    validatevec(query);

    if (k == 0 || vectors_.empty()) {
        return {};
    }

    std::vector<Searchres> res;
    res.reserve(vectors_.size());

    for (const auto& entry : vectors_) {
        const auto& id = entry.first;
        const auto& v = entry.second;
        double dist = metric.compute(query, v);
        if (observer) {
            observer(id, dist);
        }
        res.push_back({id, dist});
    }

    std::size_t limit = std::min(k, res.size());

    auto cmp = [](const Searchres& a, const Searchres& b) {
        if (a.distance != b.distance) {
            return a.distance < b.distance;
        }
        return a.id < b.id;
    };

    std::partial_sort(res.begin(), res.begin() + limit, res.end(), cmp);
    res.resize(limit);

    return res;
}