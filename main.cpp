/*
Local search optimization for TSP and Knapsack problems.

The program determines the problem type from the input filename:
files starting with "tsp" are treated as TSP, "ks" as Knapsack.

General approach:
    1. Generate an initial solution (random or heuristic).
    2. Repeatedly search the neighborhood for a better solution.
    3. If a better neighbor is found, move to it and repeat.
    4. Stop when no improving neighbor exists (local optimum).

TSP (Traveling Salesman Problem):
    Small instances (n <= 1000):
        Initial solution: random permutation.
        Neighborhood: best-improvement 2-opt (checks all pairs of edges,
        picks the swap giving the largest tour length reduction).
        When 2-opt reaches a local optimum, switches to 3-opt
        (first-improvement over all triples of edges) to escape it.
    Large instances (n > 1000):
        Initial solution: nearest neighbor heuristic (greedily builds
        a tour by always visiting the closest unvisited city).
        Neighborhood: first-improvement 2-opt with a limited scan window
        (for each edge, only checks up to 500 nearby edges to keep
        each iteration fast).

Knapsack:
    Initial solution: random greedy (shuffle items, then greedily
        add items that fit into remaining capacity).
    Neighborhood (Hamming distance):
        Hamming-1: flip one bit (add or remove a single item).
        Hamming-2: swap one included item with one excluded item.
    Best-improvement: evaluates all neighbors, both Hamming-1 and -2,
    picks the one with the highest value (or lowest penalty if overweight).
    Infeasible solutions are penalized proportionally to the
        excess weight, allowing the search to pass through them
        but strongly preferring feasible ones.
*/

#include "tsp.h"
#include "knapsack.h"
#include "solver.h"
#include <iostream>
#include <string>

bool startsWith(const std::string& s, const std::string& prefix) {
    if (s.size() < prefix.size()) return false;
    for (int i = 0; i < (int)prefix.size(); i++)
        if (s[i] != prefix[i]) return false;
    return true;
}

std::string getBasename(const std::string& path) {
    int pos = -1;
    for (int i = 0; i < (int)path.size(); i++)
        if (path[i] == '/' || path[i] == '\\') pos = i;
    return (pos >= 0) ? path.substr(pos + 1) : path;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./solver <filename>\n";
        return 1;
    }

    std::string filename = argv[1];
    std::string base = getBasename(filename);

    if (startsWith(base, "tsp")) {
        TSP tsp;
        tsp.load(filename);
        std::cout << "TSP, " << tsp.n << " cities\n";

        if (tsp.n > 1000) {
            std::cout << "N > 1000, using 2-opt...\n";
            Solution tour = tsp.nearestNeighborTour();
            std::cout << "Nearest neighbor tour = " << tsp.f(tour) << "\n";
            int iter = 0, max_iter = 1500;
            while (tsp.improve2optFirst(tour) && iter <= max_iter) {
                iter++;
                if (iter % 100 == 0)
                    std::cout << "  iter " << iter
                              << ", len = " << tsp.f(tour) << "\n";
            }
            if (iter <= max_iter){
                std::cout << "Converged after " << iter << " iters\n";
            } else {
                std::cout << "Didn't converge in 1500 iters\n";
            }
            std::cout << "Final = " << tsp.f(tour) << "\n";
            std::cout << "Tour:";
            int show = 20;
            for (int i = 0; i < show; i++) std::cout << " " << tour[i];
            std::cout << " ...\n";
        } else {
            std::cout << "N <= 1000, using 3-opt...\n";
            Solver solver(&tsp);
            Solution best = solver.solve();
            std::cout << "Tour length: " << tsp.f(best) << "\nTour:";
            for (int i = 0; i < tsp.n; i++) std::cout << " " << best[i];
            std::cout << "\n";
        }

    } else if (startsWith(base, "ks")) {
        Knapsack knap;
        knap.load(filename);
        std::cout << "Knapsack, " << knap.n
                  << " items, capacity = " << knap.capacity << "\n";

        Solver solver(&knap);
        Solution best = solver.solve();

        std::cout << "Value:  " << knap.totalValue(best) << "\n";
        std::cout << "Weight: " << knap.totalWeight(best)
                  << " / " << knap.capacity << "\n";
        std::cout << "Items:";
        for (int i = 0; i < knap.n; i++)
            if (best[i]) std::cout << " " << i;
        std::cout << "\n";

    } else {
        std::cerr << "Unknown type. Filename must start with 'tsp' or 'ks'.\n";
        return 1;
    }

    return 0;
}