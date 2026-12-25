#pragma once

#include "Graph.hpp"

#include <sstream>
#include <string>

namespace lab {

inline void parse(
    std::istream& in,
    auto&... fields
) {
    std::string extra;

    if (!(in >> ... >> fields) || (in >> extra))
        throw std::invalid_argument("Invalid arguments");
}

}