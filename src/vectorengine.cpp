#include "vectorengine.hpp"
#include <stdexcept>
#include <utility>

VectorEngine::VectorEngine(std::size_t dim,
                           std::unique_ptr<SimilarityMetric> metric,
                           const std::string& logPath)
    : index_(dim),
      metric_(std::move(metric)),
      wal_(logPath) {
    if (!metric_) {
        throw std::invalid_argument("SimilarityMetric cannot be null");
    }
}

void VectorEngine::insert(const std::string& id, const vec& a) {
    if (id.empty()) {
        throw std::invalid_argument("Vector id cannot be empty");
    }
    if (a.empty()) {
        throw std::invalid_argument("Vector cannot be empty");
    }
    if (a.size() != index_.dimension()) {
        throw std::invalid_argument("Vector does not have expected dimensions");
    }

    wal_.logInsert(id, a);
    index_.insert(id, a);
}

bool VectorEngine::remove(const std::string& id) {
    if (id.empty()) {
        throw std::invalid_argument("Vector id cannot be empty");
    }

    wal_.logDelete(id);
    return index_.remove(id);
}

std::vector<Searchres> VectorEngine::search(const vec& query,
                                            std::size_t k,
                                            SearchObserver observer) const {
    return index_.search(query, k, *metric_, observer);
}

void VectorEngine::recover() {
    index_.clear();
    wal_.replay(index_);
}

void VectorEngine::setMetric(std::unique_ptr<SimilarityMetric> metric) {
    if (!metric) {
        throw std::invalid_argument("SimilarityMetric cannot be null");
    }
    metric_ = std::move(metric);
}