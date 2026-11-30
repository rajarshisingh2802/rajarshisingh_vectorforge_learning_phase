#include "similaritymetric.hpp"
#include "vectorengine.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

vec parseVector(std::istringstream& iss) {
    vec v;
    std::string token;
    while (iss >> token) {
        std::size_t idx = 0;
        double val = std::stod(token, &idx);
        if (idx != token.size()) {
            throw std::invalid_argument("Invalid number in vector: " + token);
        }
        v.push_back(val);
    }
    return v;
}

std::size_t parseK(std::istringstream& iss) {
    std::string token;
    if (!(iss >> token)) {
        throw std::invalid_argument("Missing value for k");
    }
    std::size_t idx = 0;
    long long kSigned = std::stoll(token, &idx);
    if (idx != token.size() || kSigned < 0) {
        throw std::invalid_argument("k must be a non-negative integer");
    }
    return static_cast<std::size_t>(kSigned);
}

void printHelp() {
    std::cout << "Commands:\n"
              << "  INSERT <id> <v1> <v2> ...    Insert or update a vector\n"
              << "  DELETE <id>                  Delete a vector by ID\n"
              << "  SEARCH <k> <v1> <v2> ...     Find top-k nearest vectors\n"
              << "  TRACE  <k> <v1> <v2> ...     Search and print all visited steps\n"
              << "  METRIC <l2|cosine|dot>       Switch active distance metric\n"
              << "  RECOVER                      Rebuild index from WAL file\n"
              << "  STATS                        Show dimension and vector count\n"
              << "  HELP                         Show this menu\n"
              << "  EXIT                         Quit\n";
}

} // namespace

int main(int argc, char* argv[]) {
    std::size_t dim = 3;
    std::string metricName = "l2";
    std::string walPath = "vectorforge.wal";

    try {
        if (argc >= 2) dim = std::stoull(argv[1]);
        if (argc >= 3) metricName = argv[2];
        if (argc >= 4) walPath = argv[3];

        auto metric = CreateDistanceMetric::StringToMetric(metricName);
        VectorEngine engine(dim, std::move(metric), walPath);

        std::cout << "Mini-VectorForge ready (dim=" << engine.dimension()
                  << ", metric=" << metricName
                  << ", wal=" << walPath << ")\n"
                  << "Type HELP for commands.\n";

        std::string line;
        while (true) {
            std::cout << "> ";
            if (!std::getline(std::cin, line)) {
                break;
            }

            std::istringstream iss(line);
            std::string cmd;
            if (!(iss >> cmd)) {
                continue;
            }
            cmd = toUpper(cmd);

            if (cmd == "EXIT" || cmd == "QUIT") {
                break;
            }

            try {
                if (cmd == "HELP") {
                    printHelp();
                } else if (cmd == "STATS") {
                    std::cout << "Dimension: " << engine.dimension()
                              << " | Stored vectors: " << engine.size() << "\n";
                } else if (cmd == "INSERT") {
                    std::string id;
                    if (!(iss >> id)) {
                        throw std::invalid_argument("Usage: INSERT <id> <v1> <v2> ...");
                    }
                    vec v = parseVector(iss);
                    engine.insert(id, v);
                    std::cout << "OK (inserted " << id << ")\n";
                } else if (cmd == "DELETE") {
                    std::string id;
                    if (!(iss >> id)) {
                        throw std::invalid_argument("Usage: DELETE <id>");
                    }
                    bool removed = engine.remove(id);
                    std::cout << (removed ? "OK (deleted " : "OK (not found: ") << id << ")\n";
                } else if (cmd == "SEARCH" || cmd == "TRACE") {
                    std::size_t k = parseK(iss);
                    vec query = parseVector(iss);

                    std::vector<Searchres> visited;
                    SearchObserver observer = nullptr;
                    if (cmd == "TRACE") {
                        observer = [&](const std::string& id, double dist) {
                            visited.push_back({id, dist});
                        };
                    }

                    auto results = engine.search(query, k, observer);

                    if (cmd == "TRACE") {
                        std::cout << "Visited (" << visited.size() << "):\n";
                        for (const auto& step : visited) {
                            std::cout << "  visit " << step.id << " dist=" << step.distance << "\n";
                        }
                    }

                    if (results.empty()) {
                        std::cout << "(no results)\n";
                    } else {
                        std::cout << "Top-" << results.size() << " results:\n";
                        for (std::size_t i = 0; i < results.size(); ++i) {
                            std::cout << "  " << (i + 1) << ". " << results[i].id
                                      << " (distance: " << results[i].distance << ")\n";
                        }
                    }
                } else if (cmd == "METRIC") {
                    std::string name;
                    if (!(iss >> name)) {
                        throw std::invalid_argument("Usage: METRIC <l2|cosine|dot>");
                    }
                    engine.setMetric(CreateDistanceMetric::StringToMetric(name));
                    std::cout << "OK (metric set to " << name << ")\n";
                } else if (cmd == "RECOVER") {
                    engine.recover();
                    std::cout << "OK (recovered " << engine.size() << " vectors)\n";
                } else {
                    std::cout << "Unknown command: " << cmd << " (type HELP)\n";
                }
            } catch (const std::exception& e) {
                std::cerr << "Error: " << e.what() << "\n";
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Startup error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}