#include "Input.hpp"
#include "Experiment.hpp"

#include <fstream>
#include <iostream>

using namespace lab;

void printEdges(const Forest<double>& edges) {
    for (auto [u, v, w] : edges)
        std::cout << u << " -- " << v << "  w=" << w << '\n';
}

void execute(Graph<double>& g, const std::string& line) {
    std::istringstream in(line);

    std::string cmd;

    if (!(in >> cmd))
        return;

    if (cmd == "manual") {
        int n, m;

        parse(in, n, m);

        std::cout << "Enter " << m << " lines: u v weight\n";

        g = readGraph(std::cin, n, m);
    } else if (cmd == "gen") {
        std::string type;
        int n, seed;

        parse(in, type, n, seed);

        if (seed < 0)
            throw std::invalid_argument("Negative seed");

        g = generate(type, n, seed);
    } else if (cmd == "show") {
        printEdges(g.edges());
    } else if (cmd == "components") {
        auto [groups, ns] = timed([&] {
            return components(g);
        });

        std::cout << "components=" << groups.size()
                  << " ns=" << ns << '\n';

        for (const auto& group : groups) {
            for (int v : group)
                std::cout << v << ' ';

            std::cout << '\n';
        }
    } else if (cmd == "prim" || cmd == "kruskal") {
        auto run = cmd == "prim"
            ? prim<double>
            : kruskal<double>;

        auto [forest, ns] = timed([&] {
            return run(g);
        });

        printEdges(forest);

        std::cout << "cost=" << cost(forest)
                  << " ns=" << ns << '\n';
    } else if (cmd == "compare") {
        int repeats;

        parse(in, repeats);

        std::ostringstream csv;

        compare(g, repeats, csv);

        std::cout << csv.str();

        std::ofstream file("results.csv");

        file.exceptions(
            std::ios::failbit | std::ios::badbit
        );

        file << csv.str();
        file.close();

        std::cout << "OK: results.csv\n";
    } else {
        throw std::invalid_argument("Unknown command");
    }

    if (cmd == "manual" || cmd == "gen" || cmd == "show")
        std::cout << "vertices=" << g.size()
                  << " edges=" << g.edges().size() << '\n';
}

int main() {
    Graph<double> g(0);

    std::cout << std::setprecision(15)
              << "manual N M  (vertices 0..N-1)\n"
              << "gen path|cycle|star|full N SEED\n"
              << "show | components | prim | kruskal | quit\n"
              << "compare R  (overwrites results.csv)\n";

    std::string line;

    while (std::cout << "> " && std::getline(std::cin, line)) {
        if (line == "quit")
            break;

        try {
            execute(g, line);
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << '\n';
        }
    }
}