#pragma once

#include "Graph.hpp"

#include <algorithm>
#include <numeric>
#include <queue>
#include <set>
#include <tuple>

namespace lab {

template<Weight W>
Groups components(const Graph<W>& g) {
    Groups groups;

    std::vector<bool> seen(g.size());

    for (int s = 0; s < g.size(); ++s) {
        if (seen[s])
            continue;

        auto& queue = groups.emplace_back();

        queue.push_back(s);
        seen[s] = true;

        for (std::size_t i = 0; i < queue.size(); ++i) {
            for (auto e : g.neighbors(queue[i])) {
                if (seen[e.to])
                    continue;

                seen[e.to] = true;
                queue.push_back(e.to);
            }
        }
    }

    return groups;
}

class DSU {
private:
    std::vector<int> parent;
    std::vector<int> sizes;

    int root(int v) {
        while (v != parent[v]) {
            parent[v] = parent[parent[v]];
            v = parent[v];
        }

        return v;
    }

public:
    explicit DSU(int n)
        : parent(n), sizes(n, 1) {

        std::iota(parent.begin(), parent.end(), 0);
    }

    bool join(int u, int v) {
        u = root(u);
        v = root(v);

        if (u == v)
            return false;

        if (sizes[u] < sizes[v])
            std::swap(u, v);

        parent[v] = u;
        sizes[u] += sizes[v];

        return true;
    }
};

template<Weight W>
Forest<W> kruskal(const Graph<W>& g) {
    auto edges = g.edges();

    std::ranges::sort(edges, {}, &Edge<W>::weight);

    DSU sets(g.size());

    Forest<W> result;

    for (auto e : edges) {
        if (sets.join(e.from, e.to))
            result.push_back(e);
    }

    return result;
}

template<Weight W>
Forest<W> prim(const Graph<W>& g) {
    auto heavier = [](const Edge<W>& a, const Edge<W>& b) {
        return a.weight > b.weight;
    };

    std::priority_queue<
        Edge<W>,
        Forest<W>,
        decltype(heavier)
    > q;

    std::vector<bool> used(g.size());

    Forest<W> result;

    auto visit = [&](int v) {
        used[v] = true;

        for (auto e : g.neighbors(v)) {
            if (!used[e.to])
                q.push(e);
        }
    };

    for (int s = 0; s < g.size(); ++s) {
        if (used[s])
            continue;

        visit(s);

        while (!q.empty()) {
            auto edge = q.top();

            q.pop();

            if (used[edge.to])
                continue;

            result.push_back(edge);

            visit(edge.to);
        }
    }

    return result;
}

template<Weight W>
long double cost(const Forest<W>& f) {
    return std::ranges::fold_left(
        f,
        0.0L,
        [](long double sum, auto e) {
            return sum + e.weight;
        }
    );
}

template<Weight W>
bool agree(
    const Graph<W>& g,
    const Forest<W>& a,
    const Forest<W>& b
) {
    if (a.size() != b.size() ||
        a.size() + components(g).size() !=
            static_cast<std::size_t>(g.size()))
        return false;

    auto key = [](Edge<W> e) {
        return std::tuple{
            std::min(e.from, e.to),
            std::max(e.from, e.to),
            e.weight
        };
    };

    std::set<std::tuple<int, int, W>> input;

    for (auto e : g.edges())
        input.insert(key(e));

    auto valid = [&](const Forest<W>& f) {
        DSU sets(g.size());

        for (auto e : f) {
            if (!input.contains(key(e)) ||
                !sets.join(e.from, e.to))
                return false;
        }

        return true;
    };

    auto weights = [](const Forest<W>& f) {
        std::vector<W> w;

        for (auto e : f)
            w.push_back(e.weight);

        std::ranges::sort(w);

        return w;
    };

    return valid(a) &&
           valid(b) &&
           weights(a) == weights(b);
}

}