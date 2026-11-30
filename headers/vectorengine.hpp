#pragma once
#include "similaritymetric.hpp"
#include "vectorindex.hpp"
#include "writeaheadlog.hpp"
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class VectorEngine {
private:
    VectorIndex index_;
    std::unique_ptr<SimilarityMetric> metric_;
    WriteAheadLog wal_;

public:
    VectorEngine(std::size_t dim,
                 std::unique_ptr<SimilarityMetric> metric,
                 const std::string& logPath);

    void insert(const std::string& id, const vec& a);
    bool remove(const std::string& id);

    std::vector<Searchres> search(const vec& query,
                                  std::size_t k,
                                  SearchObserver observer = nullptr) const;

    void recover();
    void setMetric(std::unique_ptr<SimilarityMetric> metric);

    std::size_t dimension() const { return index_.dimension(); }
    std::size_t size() const { return index_.size(); }
};