#pragma once

#include "Algorithms.hpp"

#include <chrono>
#include <random>
#include <iomanip>
#include <ostream>

namespace lab {

inline auto timed(auto run) {
    using namespace std::chrono;

    auto start = steady_clock::now();

    auto result = run();

    auto ns = duration_cast<nanoseconds>(
        steady_clock::now() - start
    ).count();

    return std::pair{
        std::move(result),
        ns
    };
}

template<Weight W>
void compare(
    const Graph<W>& g,
    int repeats,
    std::ostream& out
) {
    if (repeats < 1 || repeats > 100)
        throw std::invalid_argument("Repeats: 1..100");

    out << "vertices,edges,order,run,"
           "prim_ns,kruskal_ns,cost\n";

    auto edges = g.edges();

    std::ranges::sort(edges, {}, &Edge<W>::weight);

    std::mt19937 rng(42);

    for (std::string_view order : {"asc", "desc", "random"}) {
        if (order == "desc")
            std::ranges::reverse(edges);

        if (order == "random")
            std::ranges::shuffle(edges, rng);

        Graph<W> input(g.size(), edges);

        for (int i = 1; i <= repeats; ++i) {
            auto first = i % 2 ? prim<W> : kruskal<W>;

            auto second = i % 2 ? kruskal<W> : prim<W>;

            auto [a, t1] = timed([&] {
                return first(input);
            });

            auto [b, t2] = timed([&] {
                return second(input);
            });

            if (!agree(input, a, b))
                throw std::logic_error("Check failed");

            if (i % 2 == 0)
                std::swap(t1, t2);

            out << g.size() << ','
                << edges.size() << ','
                << order << ','
                << i << ','
                << t1 << ','
                << t2 << ','
                << std::setprecision(18)
                << cost(a) << '\n';
        }
    }

    if (!out)
        throw std::runtime_error("CSV write failed");
}

}