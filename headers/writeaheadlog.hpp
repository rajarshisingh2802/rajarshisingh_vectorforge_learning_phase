#pragma once
#include "types.hpp"
#include <cstddef>
#include <fstream>
#include <string>

class VectorIndex;

class WriteAheadLog {
private:
    std::string filePath_;
    std::ofstream outFile_;
    std::size_t seqNum_ = 0;

    std::size_t readLastSeqNum() const;

public:
    explicit WriteAheadLog(const std::string& filePath);
    ~WriteAheadLog() = default;

    WriteAheadLog(const WriteAheadLog&) = delete;
    WriteAheadLog& operator=(const WriteAheadLog&) = delete;

    void logInsert(const std::string& id, const vec& v);
    void logDelete(const std::string& id);
    void replay(VectorIndex& index);
};