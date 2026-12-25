#include <limits>
#include <sstream>
#include <gtest/gtest.h>

#include "Input.hpp"
#include "Experiment.hpp"

using namespace lab;

static_assert(Weight<int>);
static_assert(Weight<double>);
static_assert(!Weight<bool>);

TEST(Graph, BothDirectionsAndIsolate) {
    Graph<int> g(3, {{0, 1, -2}});

    auto left = g.neighbors(0);
    auto right = g.neighbors(1);

    ASSERT_EQ(left.size(), 1u);
    ASSERT_EQ(right.size(), 1u);

    EXPECT_EQ(left[0].to, 1);
    EXPECT_EQ(right[0], (Edge<int>{1, 0, -2}));
    EXPECT_TRUE(g.neighbors(2).empty());
    EXPECT_EQ(g.edges().size(), 1u);
}

TEST(Graph, RejectsInvalidData) {
    const auto inf = std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        Graph<int>(-1),
        std::invalid_argument
    );

    EXPECT_THROW(
        Graph<int>(2, {{0, 2, 1}}),
        std::out_of_range
    );

    EXPECT_THROW(
        Graph<int>(2, {{-1, 0, 1}}),
        std::out_of_range
    );

    EXPECT_THROW(
        Graph<int>(1, {{0, 0, 1}}),
        std::invalid_argument
    );

    EXPECT_THROW(
        Graph<double>(2, {{0, 1, inf}}),
        std::invalid_argument
    );
}

TEST(Generation, ReproducibleTopologies) {
    constexpr int n = 5;

    auto path = generate("path", n, 42);
    auto star = generate("star", n, 42);
    auto ring = generate("cycle", n, 42);
    auto full = generate("full", n, 42);
    auto again = generate("full", n, 42);

    EXPECT_EQ(path.edges().size(), 4u);
    EXPECT_EQ(path.neighbors(2).size(), 2u);
    EXPECT_EQ(star.neighbors(0).size(), 4u);
    EXPECT_EQ(ring.neighbors(0).size(), 2u);
    EXPECT_EQ(ring.edges().size(), 5u);
    EXPECT_EQ(full.edges().size(), 10u);
    EXPECT_EQ(full.edges(), again.edges());
}

TEST(Generation, InvalidParameters) {
    EXPECT_THROW(
        generate("cycle", 2, 1),
        std::invalid_argument
    );

    EXPECT_THROW(
        generate("other", 5, 1),
        std::invalid_argument
    );

    EXPECT_THROW(
        generate("full", 1001, 1),
        std::invalid_argument
    );
}

TEST(Components, IncludesIsolatedVertices) {
    Graph<int> g(5, {
        {1, 0, 7},
        {4, 3, 0}
    });

    auto groups = components(g);

    EXPECT_EQ(
        groups,
        (Groups{{0, 1}, {2}, {3, 4}})
    );

    EXPECT_TRUE(components(Graph<int>(0)).empty());
}

TEST(Forest, ParallelEdgesAndNegativeCost) {
    Graph<double> g(4, {
        {0, 1, 7},
        {0, 1, 1.5},
        {1, 2, -2},
        {0, 2, 4},
        {2, 3, 0}
    });

    auto a = prim(g);
    auto b = kruskal(g);

    EXPECT_EQ(a.size(), 3u);
    EXPECT_EQ(b.size(), 3u);

    EXPECT_EQ(cost(a), -0.5L);
    EXPECT_EQ(cost(b), -0.5L);
}

TEST(Forest, DisconnectedAndIsolated) {
    Graph<int> g(6, {
        {0, 1, 1},
        {0, 2, 5},
        {1, 2, 2},
        {3, 4, 8}
    });

    auto a = prim(g);
    auto b = kruskal(g);

    EXPECT_EQ(a.size(), 3u);
    EXPECT_EQ(b.size(), 3u);

    EXPECT_EQ(cost(a), 11);
    EXPECT_EQ(cost(b), 11);
}

TEST(Forest, NoEdges) {
    for (int n : {0, 1, 3}) {
        Graph<int> g(n);

        auto a = prim(g);
        auto b = kruskal(g);

        EXPECT_TRUE(a.empty());
        EXPECT_TRUE(b.empty());
    }
}

TEST(Forest, TiesAllowDifferentTrees) {
    Graph<int> g(4, {
        {0, 1, 1},
        {1, 2, 1},
        {2, 3, 1},
        {3, 0, 1}
    });

    Forest<int> a{
        {0, 1, 1},
        {1, 2, 1},
        {2, 3, 1}
    };

    Forest<int> b{
        {3, 0, 1},
        {2, 3, 1},
        {1, 2, 1}
    };

    bool ok = agree(g, a, b);

    EXPECT_TRUE(ok);
    EXPECT_TRUE(agree(g, prim(g), kruskal(g)));
}

TEST(Forest, RejectsCycleAndMissingEdge) {
    Graph<int> g(4, {
        {0, 1, 1},
        {1, 2, 1},
        {2, 0, 1},
        {2, 3, 1}
    });

    Forest<int> cycle{
        {0, 1, 1},
        {1, 2, 1},
        {2, 0, 1}
    };

    Forest<int> fake{
        {0, 1, 1},
        {1, 2, 1},
        {1, 3, 1}
    };

    auto result = prim(g);

    EXPECT_FALSE(agree(g, cycle, result));
    EXPECT_FALSE(agree(g, fake, result));
    EXPECT_FALSE(agree(g, {}, result));
}

TEST(Experiment, ThreeOrdersAndTwoRepetitions) {
    auto g = generate("full", 6, 9);
    auto before = g.edges();

    std::ostringstream csv;

    compare(g, 2, csv);

    auto text = csv.str();

    EXPECT_EQ(std::ranges::count(text, '\n'), 7);

    EXPECT_TRUE(text.contains("asc,1,"));
    EXPECT_TRUE(text.contains("desc,2,"));
    EXPECT_TRUE(text.contains("random,1,"));

    EXPECT_EQ(g.edges(), before);
}

TEST(Experiment, BadParametersAndStream) {
    Graph<int> g(1);

    std::ostringstream csv;

    EXPECT_THROW(
        compare(g, 0, csv),
        std::invalid_argument
    );

    csv.setstate(std::ios::badbit);

    EXPECT_THROW(
        compare(g, 1, csv),
        std::runtime_error
    );
}

TEST(Experiment, SeededGraphs) {
    for (unsigned seed = 0; seed < 30; ++seed) {
        auto g = generate("full", 8, seed);

        auto a = prim(g);
        auto b = kruskal(g);

        EXPECT_TRUE(agree(g, a, b)) << seed;
    }
}

TEST(Input, ReadsWeightedGraph) {
    std::istringstream input(
        "0 1 1.25\n"
        "1 2 -2\n"
    );

    auto g = readGraph(input, 3, 2);

    EXPECT_EQ(cost(prim(g)), -0.75L);
}

TEST(Input, RejectsBrokenRows) {
    std::istringstream missing("0 1\n");
    std::istringstream extra("1 0 2 x\n");
    std::istringstream empty;

    EXPECT_THROW(
        readGraph(missing, 2, 1),
        std::invalid_argument
    );

    EXPECT_THROW(
        readGraph(extra, 2, 1),
        std::invalid_argument
    );

    EXPECT_THROW(
        readGraph(empty, 2, 1),
        std::invalid_argument
    );

    EXPECT_THROW(
        readGraph(empty, 2, -1),
        std::invalid_argument
    );
}

TEST(Forest, RejectsMoreExpensiveTree) {
    Graph<int> g(3, {
        {0, 1, 1},
        {1, 2, 2},
        {0, 2, 3}
    });

    Forest<int> expensive{
        {0, 1, 1},
        {0, 2, 3}
    };

    auto optimal = prim(g);

    EXPECT_FALSE(agree(g, optimal, expensive));
}