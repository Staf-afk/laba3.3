#pragma once

#include <concepts>
#include <functional>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace lab {

template<class T>
concept Weight =
    std::signed_integral<T> || std::floating_point<T>;

template<std::regular K, std::default_initializable V>
requires std::invocable<std::hash<K>, const K&>
class HashDictionary {
private:
    std::unordered_map<K, V> data;

public:
    V& getOrCreate(const K& key);

    const V& getOrEmpty(const K& key) const;
};

template<Weight W>
struct Edge {
    int from;
    int to;
    W weight;

    bool operator==(const Edge&) const = default;
};

template<Weight W>
class Graph {
private:
    int n;

    std::vector<Edge<W>> links;

    HashDictionary<int, std::vector<Edge<W>>> adj;

    void check(int v) const;

public:
    explicit Graph(
        int count,
        std::vector<Edge<W>> edges = {}
    );

    int size() const;

    const std::vector<Edge<W>>& edges() const;

    std::span<const Edge<W>> neighbors(int v) const;
};

Graph<double> generate(
    std::string_view type,
    int n,
    unsigned seed
);

}

#include "../src/Graph.tpp"