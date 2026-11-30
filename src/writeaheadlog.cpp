#include "writeaheadlog.hpp"
#include "vectorindex.hpp"
#include <iomanip>
#include <sstream>
#include <stdexcept>

WriteAheadLog::WriteAheadLog(const std::string& filePath)
    : filePath_(filePath), seqNum_(readLastSeqNum()) {
    outFile_.open(filePath_, std::ios::out | std::ios::app);
    if (!outFile_.is_open()) {
        throw std::runtime_error("Failed to open WAL file: " + filePath_);
    }
}

std::size_t WriteAheadLog::readLastSeqNum() const {
    std::ifstream inFile(filePath_);
    if (!inFile.is_open()) {
        return 0;
    }

    std::string line;
    std::size_t maxSeq = 0;
    while (std::getline(inFile, line)) {
        if (line.empty()) {
            continue;
        }
        std::istringstream iss(line);
        std::size_t seq = 0;
        if (iss >> seq && seq > maxSeq) {
            maxSeq = seq;
        }
    }
    return maxSeq;
}

void WriteAheadLog::logInsert(const std::string& id, const vec& v) {
    ++seqNum_;
    outFile_ << seqNum_ << " INSERT " << id << std::setprecision(17);
    for (double val : v) {
        outFile_ << ' ' << val;
    }
    outFile_ << '\n';
    outFile_.flush();

    if (!outFile_) {
        throw std::runtime_error("Failed to write INSERT to WAL: " + filePath_);
    }
}

void WriteAheadLog::logDelete(const std::string& id) {
    ++seqNum_;
    outFile_ << seqNum_ << " DELETE " << id << '\n';
    outFile_.flush();

    if (!outFile_) {
        throw std::runtime_error("Failed to write DELETE to WAL: " + filePath_);
    }
}

void WriteAheadLog::replay(VectorIndex& index) {
    outFile_.flush();

    std::ifstream inFile(filePath_);
    if (!inFile.is_open()) {
        throw std::runtime_error("Failed to open WAL file for recovery: " + filePath_);
    }

    std::string line;
    std::size_t maxSeq = seqNum_;

    while (std::getline(inFile, line)) {
        if (line.empty()) {
            continue;
        }

        std::istringstream iss(line);
        std::size_t seq = 0;
        std::string op;
        std::string id;

        if (!(iss >> seq >> op >> id)) {
            throw std::runtime_error("Corrupted WAL entry: " + line);
        }

        if (seq > maxSeq) {
            maxSeq = seq;
        }

        if (op == "INSERT") {
            vec v;
            double val = 0.0;
            while (iss >> val) {
                v.push_back(val);
            }
            index.insert(id, v);
        } else if (op == "DELETE") {
            index.remove(id);
        } else {
            throw std::runtime_error("Unknown WAL operation: " + op);
        }
    }

    seqNum_ = maxSeq;
}