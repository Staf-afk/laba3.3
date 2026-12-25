#pragma once

#include "Graph.hpp"

namespace lab {

template<Weight W>
using Forest = std::vector<Edge<W>>;

using Groups = std::vector<std::vector<int>>;

template<Weight W>
Groups components(const Graph<W>& g);

template<Weight W>
Forest<W> prim(const Graph<W>& g);

template<Weight W>
Forest<W> kruskal(const Graph<W>& g);

template<Weight W>
long double cost(const Forest<W>& f);

template<Weight W>
bool agree(
    const Graph<W>& g,
    const Forest<W>& a,
    const Forest<W>& b
);

}

#include "../src/Algorithms.tpp"