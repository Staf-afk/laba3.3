#include "Input.hpp"

#include <random>

namespace lab {

Graph<double> generate(
    std::string_view type,
    int n,
    unsigned seed
) {
    if (n < 1 || n > 100000 ||
        (type == "cycle" && n < 3) ||
        (type == "full" && n > 1000))
        throw std::invalid_argument("Invalid graph size");

    std::mt19937 rng(seed);

    std::uniform_int_distribution<int> weight(1, 100);

    std::vector<Edge<double>> edges;

    auto add = [&](int u, int v) {
        edges.push_back({
            u,
            v,
            static_cast<double>(weight(rng))
        });
    };

    if (type == "full") {
        for (int u = 0; u < n; ++u) {
            for (int v = u + 1; v < n; ++v)
                add(u, v);
        }
    } else if (
        type == "path" ||
        type == "cycle" ||
        type == "star"
    ) {
        for (int v = 1; v < n; ++v)
            add(type == "star" ? 0 : v - 1, v);

        if (type == "cycle")
            add(n - 1, 0);
    } else {
        throw std::invalid_argument("Unknown topology");
    }

    return Graph<double>(n, std::move(edges));
}

Graph<double> readGraph(
    std::istream& in,
    int n,
    int m
) {
    if (n < 0 || n > 100000 ||
        m < 0 || m > 500000)
        throw std::invalid_argument("Invalid size");

    std::vector<Edge<double>> edges;

    edges.reserve(m);

    for (int i = 0; i < m; ++i) {
        std::string line;

        if (!std::getline(in, line))
            throw std::invalid_argument("Missing edge");

        std::istringstream row(line);

        Edge<double> e{};

        parse(row, e.from, e.to, e.weight);

        edges.push_back(e);
    }

    return Graph<double>(n, std::move(edges));
}

}