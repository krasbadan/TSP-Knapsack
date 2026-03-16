#pragma once
#include "task.h"
#include "helpers.h"
#include <fstream>
#include <iostream>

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
};