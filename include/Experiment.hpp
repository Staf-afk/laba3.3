#pragma once

#include "Algorithms.hpp"
#include <ostream>

namespace lab {

inline auto timed(auto run);

template<Weight W>
void compare(
    const Graph<W>& g,
    int repeats,
    std::ostream& out
);

}

#include "../src/Experiment.tpp"