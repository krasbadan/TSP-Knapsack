#pragma once
#include "task.h"
#include "helpers.h"
#include <fstream>
#include <iostream>
#include <cstdlib>

struct ItemInfo {
    int id;
    int v, w;
    double density;
};

inline int compareItems(const void* a, const void* b) {
    const ItemInfo* itemA = (const ItemInfo*)a;
    const ItemInfo* itemB = (const ItemInfo*)b;
    if (itemA->density < itemB->density) return 1;
    if (itemA->density > itemB->density) return -1;
    return 0;
}

struct BBSolverHelper {
    int n, capacity;
    ItemInfo* items;
    long long* partialsum_w;
    long long* partialsum_v;
    int best_val;
    int* best_sol_data;
    int* cur_sol_data;

    double get_bound(int idx, int cur_w, int cur_v) {
        int rem_w = capacity - cur_w;
        if (rem_w <= 0) return cur_v;

        long long target = partialsum_w[idx] + rem_w;
        int low = idx, high = n;
        int k = idx;
        while (low <= high) {
            int mid = low + (high - low) / 2;
            if (partialsum_w[mid] <= target) {
                k = mid;
                low = mid + 1;
            } else {
                high = mid - 1;
            }
        }

        double bound = cur_v + (partialsum_v[k] - partialsum_v[idx]);
        long long rem_after = rem_w - (partialsum_w[k] - partialsum_w[idx]);

        if (k < n) {
            bound += rem_after * items[k].density;
        }
        return bound;
    }

    void dfs(int idx, int cur_w, int cur_v) {
        if (cur_w > capacity) return;
        if (idx == n) {
            if (cur_v > best_val) {
                best_val = cur_v;
                for (int i = 0; i < n; i++) best_sol_data[i] = 0;
                for (int i = 0; i < n; i++) {
                    if (cur_sol_data[i]) best_sol_data[items[i].id] = 1;
                }
            }
            return;
        }

        if (get_bound(idx, cur_w, cur_v) <= best_val) return;

        if (cur_w + items[idx].w <= capacity) {
            cur_sol_data[idx] = 1;
            dfs(idx + 1, cur_w + items[idx].w, cur_v + items[idx].v);
        }

        cur_sol_data[idx] = 0;
        dfs(idx + 1, cur_w, cur_v);
    }
};

class Knapsack : public Task {
public:
    int n;
    int capacity;
    int* val;
    int* weight;

    Knapsack() : n(0), capacity(0), val(nullptr), weight(nullptr) {}
    ~Knapsack() { delete[] val; delete[] weight; }

    void load(const std::string& filename) override {
        std::ifstream fin(filename);
        if (!fin) { std::cerr << "Cannot open " << filename << "\n"; exit(1); }
        fin >> n >> capacity;
        val = new int[n];
        weight = new int[n];
        for (int i = 0; i < n; i++) fin >> val[i] >> weight[i];
    }

    int totalWeight(const Solution& x) const {
        int w = 0;
        for (int i = 0; i < n; i++) if (x[i]) w += weight[i];
        return w;
    }

    int totalValue(const Solution& x) const {
        int v = 0;
        for (int i = 0; i < n; i++) if (x[i]) v += val[i];
        return v;
    }

    double f(const Solution& x) const override {
        int w = totalWeight(x);
        int v = totalValue(x);
        if (w <= capacity) return -(double)v;
        return (double)(w - capacity) * 1000.0;
    }

    Solution random() override {
        Solution x(n);
        int* perm = new int[n];
        for (int i = 0; i < n; i++) { perm[i] = i; x[i] = 0; }
        shuffle_arr(perm, n, rng);
        int curW = 0;
        for (int i = 0; i < n; i++) {
            int idx = perm[i];
            if (curW + weight[idx] <= capacity) {
                x[idx] = 1;
                curW += weight[idx];
            }
        }
        delete[] perm;
        return x;
    }

    bool findBestNeighbor(const Solution& x, Solution& best) override {
        int curW = totalWeight(x);
        int curV = totalValue(x);
        double bestF = f(x);
        bool improved = false;
        best = x;

        // Hamming-1
        for (int i = 0; i < n; i++) {
            int nw = x[i] ? curW - weight[i] : curW + weight[i];
            int nv = x[i] ? curV - val[i] : curV + val[i];
            double nf = (nw <= capacity) ? -(double)nv : (double)(nw - capacity) * 1000.0;
            if (nf < bestF - 1e-10) {
                bestF = nf;
                best = x;
                best[i] = 1 - best[i];
                improved = true;
            }
        }

        // Hamming-2
        int nOnes = 0, nZeros = 0;
        for (int i = 0; i < n; i++) { if (x[i]) nOnes++; else nZeros++; }
        int* ones = new int[nOnes];
        int* zeros = new int[nZeros];
        int oi = 0, zi = 0;
        for (int i = 0; i < n; i++) {
            if (x[i]) ones[oi++] = i;
            else zeros[zi++] = i;
        }

        for (int a = 0; a < nOnes; a++) {
            for (int b = 0; b < nZeros; b++) {
                int i = ones[a], j = zeros[b];
                int nw = curW - weight[i] + weight[j];
                int nv = curV - val[i] + val[j];
                double nf = (nw <= capacity) ? -(double)nv : (double)(nw - capacity) * 1000.0;
                if (nf < bestF - 1e-10) {
                    bestF = nf;
                    best = x;
                    best[i] = 0;
                    best[j] = 1;
                    improved = true;
                }
            }
        }
        delete[] ones;
        delete[] zeros;
        return improved;
    }

    Solution solveBB() {
        ItemInfo* items = new ItemInfo[n];
        for (int i = 0; i < n; i++) {
            items[i].id = i;
            items[i].v = val[i];
            items[i].w = weight[i];
            items[i].density = (weight[i] > 0) ? (double)val[i] / weight[i] : 1e300;
        }
        
        std::qsort(items, n, sizeof(ItemInfo), compareItems);

        long long* partialsum_w = new long long[n + 1];
        long long* partialsum_v = new long long[n + 1];
        partialsum_w[0] = 0;
        partialsum_v[0] = 0;
        for (int i = 0; i < n; i++) {
            partialsum_w[i + 1] = partialsum_w[i] + items[i].w;
            partialsum_v[i + 1] = partialsum_v[i] + items[i].v;
        }

        int best_val = 0;
        int* best_sol_data = new int[n];
        int* cur_sol_data = new int[n];
        for (int i = 0; i < n; i++) {
            best_sol_data[i] = 0;
            cur_sol_data[i] = 0;
        }

        int init_w = 0;
        for (int i = 0; i < n; i++) {
            if (init_w + items[i].w <= capacity) {
                init_w += items[i].w;
                best_val += items[i].v;
                best_sol_data[items[i].id] = 1;
            }
        }

        BBSolverHelper solver;
        solver.n = n;
        solver.capacity = capacity;
        solver.items = items;
        solver.partialsum_w = partialsum_w;
        solver.partialsum_v = partialsum_v;
        solver.best_val = best_val;
        solver.best_sol_data = best_sol_data;
        solver.cur_sol_data = cur_sol_data;

        solver.dfs(0, 0, 0);

        Solution best_sol(n);
        for (int i = 0; i < n; i++) {
            best_sol[i] = solver.best_sol_data[i];
        }

        delete[] items;
        delete[] partialsum_w;
        delete[] partialsum_v;
        delete[] best_sol_data;
        delete[] cur_sol_data;

        return best_sol;
    }

    Solution solveGA() {
        int pop_size = 50;
        int generations = 300;
        double mut_rate = 1/n;

        Solution* pop = new Solution[pop_size];
        Solution* new_pop = new Solution[pop_size];
        double* fitness = new double[pop_size];

        for (int i = 0; i < pop_size; i++) {
            pop[i] = random();
            fitness[i] = -f(pop[i]); 
        }

        Solution global_best(n);
        double global_best_fit = -1e300;

        std::uniform_real_distribution<double> u01(0.0, 1.0);
        std::uniform_int_distribution<int> dist(0, pop_size - 1);

        for (int gen = 0; gen < generations; gen++) {
            int best_idx = 0;
            for (int i = 1; i < pop_size; i++) {
                if (fitness[i] > fitness[best_idx]) best_idx = i;
            }

            if (fitness[best_idx] > global_best_fit) {
                global_best_fit = fitness[best_idx];
                global_best = pop[best_idx];
            }

            // bestest specimen gets to survive unchanged
            new_pop[0] = pop[best_idx]; 

            for (int i = 1; i < pop_size; i++) {
                // Choosing parents via mortal combat
                int a = dist(rng);
                int b = dist(rng);
                int p1 = (fitness[a] > fitness[b]) ? a : b;

                a = dist(rng);
                b = dist(rng);
                int p2 = (fitness[a] > fitness[b]) ? a : b;

                Solution child(n);
                for (int j = 0; j < n; j++) {
                    // Crossover
                    child[j] = (u01(rng) < 0.5) ? pop[p1][j] : pop[p2][j];
                    // Mutation
                    if (u01(rng) < mut_rate) {
                        child[j] = 1 - child[j];
                    }
                }
                new_pop[i] = child;
            }

            Solution* temp = pop;
            pop = new_pop;
            new_pop = temp;

            for (int i = 0; i < pop_size; i++) {
                fitness[i] = -f(pop[i]);
            }
        }

        delete[] pop;
        delete[] new_pop;
        delete[] fitness;

        return global_best;
    }

    Solution solveGreedy() {
        Solution sol(n);
        for (int i = 0; i < n; i++) {
            sol[i] = 0;
        }

        ItemInfo* items = new ItemInfo[n];
        for (int i = 0; i < n; i++) {
            items[i].id = i;
            items[i].v = val[i];
            items[i].w = weight[i];
            items[i].density = (weight[i] > 0) ? (double)val[i] / weight[i] : 1e300;
        }
        
        std::qsort(items, n, sizeof(ItemInfo), compareItems);

        int current_w = 0;
        for (int i = 0; i < n; i++) {
            if (current_w + items[i].w <= capacity) {
                current_w += items[i].w;
                sol[items[i].id] = 1;
            }
        }

        delete[] items;
        return sol;
    }
};