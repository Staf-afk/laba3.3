#pragma once

#include "Graph.hpp"
#include <istream>

namespace lab {

inline void parse(
    std::istream& in,
    auto&... fields
);

Graph<double> readGraph(
    std::istream& in,
    int n,
    int m
);

}

#include "../src/Input.tpp"