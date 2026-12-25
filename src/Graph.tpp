#pragma once

#include <cmath>
#include <stdexcept>
#include <utility>

namespace lab {

template<std::regular K, std::default_initializable V>
requires std::invocable<std::hash<K>, const K&>
V& HashDictionary<K, V>::getOrCreate(const K& key) {
    return data[key];
}

template<std::regular K, std::default_initializable V>
requires std::invocable<std::hash<K>, const K&>
const V& HashDictionary<K, V>::getOrEmpty(
    const K& key
) const {
    static const V empty{};

    auto it = data.find(key);

    return it == data.end() ? empty : it->second;
}

template<Weight W>
void Graph<W>::check(int v) const {
    if (v < 0 || v >= n)
        throw std::out_of_range("Invalid vertex");
}

template<Weight W>
Graph<W>::Graph(
    int count,
    std::vector<Edge<W>> edges
)
    : n(count), links(std::move(edges)) {

    if (n < 0)
        throw std::invalid_argument("Negative size");

    for (auto [u, v, w] : links) {
        check(u);
        check(v);

        if (u == v || !std::isfinite(w))
            throw std::invalid_argument(
                "Loop or invalid weight"
            );

        adj.getOrCreate(u).push_back({u, v, w});
        adj.getOrCreate(v).push_back({v, u, w});
    }
}

template<Weight W>
int Graph<W>::size() const {
    return n;
}

template<Weight W>
const std::vector<Edge<W>>& Graph<W>::edges() const {
    return links;
}

template<Weight W>
std::span<const Edge<W>> Graph<W>::neighbors(int v) const {
    check(v);

    return adj.getOrEmpty(v);
}

}