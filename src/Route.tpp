#pragma once

#include "Algorithms.hpp"
#include <algorithm>
#include <limits>
#include <optional>
#include <queue>
#include <stdexcept>

namespace lab {

template<Weight W>
std::optional<Forest<W>> fastestRoute(
    const Graph<W>& g,
    int start,
    int finish
) {
    const int n = g.size();

    if (start < 0 || finish < 0 || start >= n || finish >= n)
        throw std::out_of_range("Проверь номера пунктов.");

    for (auto e : g.edges())
        if (e.weight < 0)
            throw std::invalid_argument(
                "Время в пути не может быть отрицательным."
            );

    using State = std::pair<long double, int>;

    std::priority_queue<
        State,
        std::vector<State>,
        std::greater<>
    > queue;

    std::vector<long double> dist(
        n,
        std::numeric_limits<long double>::infinity()
    );

    std::vector<Edge<W>> prev(n);

    dist[start] = 0;
    queue.emplace(0, start);

    while (!queue.empty()) {
        auto [time, u] = queue.top();
        queue.pop();

        if (time != dist[u])
            continue;

        if (u == finish)
            break;

        for (auto e : g.neighbors(u)) {
            const auto next = time + e.weight;

            if (next >= dist[e.to])
                continue;

            dist[e.to] = next;
            prev[e.to] = e;

            queue.emplace(next, e.to);
        }
    }

    if (!std::isfinite(dist[finish]))
        return std::nullopt;

    Forest<W> path;

    for (int v = finish; v != start; v = prev[v].from)
        path.push_back(prev[v]);

    std::ranges::reverse(path);

    return path;
}

}
