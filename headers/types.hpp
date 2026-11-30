#pragma once
#include <functional>
#include <string>
#include <vector>

using vec = std::vector<double>;
using SearchObserver = std::function<void(const std::string&, double)>;

struct Searchres {
    std::string id;
    double distance;
};