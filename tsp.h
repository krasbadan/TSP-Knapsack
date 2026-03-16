#pragma once
#include "task.h"
#include "helpers.h"
#include <fstream>
#include <iostream>
#include <cmath>

class TSP : public Task {
public:
    int n;
    double* cx;
    double* cy;

    TSP() : n(0), cx(nullptr), cy(nullptr) {}
    ~TSP() { delete[] cx; delete[] cy; }

    void load(const std::string& filename) override {
        std::ifstream fin(filename);
        if (!fin) { std::cerr << "Cannot open " << filename << "\n"; exit(1); }
        fin >> n;
        cx = new double[n];
        cy = new double[n];
        for (int i = 0; i < n; i++) fin >> cx[i] >> cy[i];
    }

    double d(int i, int j) const {
        double dx = cx[i] - cx[j], dy = cy[i] - cy[j];
        return std::sqrt(dx * dx + dy * dy);
    }

    double f(const Solution& tour) const override {
        double total = 0;
        for (int i = 0; i < n; i++)
            total += d(tour[i], tour[(i + 1) % n]);
        return total;
    }

    Solution random() override {
        Solution tour(n);
        for (int i = 0; i < n; i++) tour[i] = i;
        shuffle_arr(tour.data, n, rng);
        return tour;
    }

    Solution nearestNeighborTour() {
        bool* vis = new bool[n];
        for (int i = 0; i < n; i++) vis[i] = false;
        Solution tour(n);
        std::uniform_int_distribution<int> uid(0, n - 1);
        int cur = uid(rng);
        tour[0] = cur;
        vis[cur] = true;
        for (int step = 1; step < n; step++) {
            int best = -1;
            double bestD = 1e18;
            for (int j = 0; j < n; j++) {
                if (!vis[j]) {
                    double dd = d(cur, j);
                    if (dd < bestD) { bestD = dd; best = j; }
                }
            }
            tour[step] = best;
            vis[best] = true;
            cur = best;
        }
        delete[] vis;
        return tour;
    }

    bool improve2optFirst(Solution& tour) {
        int maxJ = 500;
        if (maxJ > n) maxJ = n;

        for (int i = 0; i < n - 1; i++) {
            int jEnd = i + 2 + maxJ;
            if (jEnd > n) jEnd = n;
            for (int j = i + 2; j < jEnd; j++) {
                if (i == 0 && j == n - 1) continue;
                double gain = d(tour[i], tour[i + 1]) + d(tour[j], tour[(j + 1) % n])
                            - d(tour[i], tour[j]) - d(tour[i + 1], tour[(j + 1) % n]);
                if (gain > 1e-10) {
                    reverse_seg(tour.data, i + 1, j);
                    return true;
                }
            }
        }
        return false;
    }

    bool improve2optBest(Solution& tour) {
        double bestGain = 0;
        int bestI = -1, bestJ = -1;
        for (int i = 0; i < n - 1; i++) {
            for (int j = i + 2; j < n; j++) {
                if (i == 0 && j == n - 1) continue;
                double gain = d(tour[i], tour[i + 1]) + d(tour[j], tour[(j + 1) % n])
                            - d(tour[i], tour[j]) - d(tour[i + 1], tour[(j + 1) % n]);
                if (gain > bestGain + 1e-10) {
                    bestGain = gain;
                    bestI = i; bestJ = j;
                }
            }
        }
        if (bestI >= 0) {
            reverse_seg(tour.data, bestI + 1, bestJ);
            return true;
        }
        return false;
    }

    bool improve3opt(Solution& tour) {
        for (int i = 0; i < n - 2; i++) {
            for (int j = i + 2; j < n - 1; j++) {
                int kmax = (i > 0) ? n : n - 1;
                for (int k = j + 2; k < kmax; k++) {
                    int A = tour[i], B = tour[i + 1];
                    int C = tour[j], D = tour[j + 1];
                    int E = tour[k % n], F = tour[(k + 1) % n];
                    double d0 = d(A, B) + d(C, D) + d(E, F);

                    if (d0 - (d(A, C) + d(B, D) + d(E, F)) > 1e-10) {
                        reverse_seg(tour.data, i + 1, j);
                        return true;
                    }
                    if (d0 - (d(A, B) + d(C, E) + d(D, F)) > 1e-10) {
                        reverse_seg(tour.data, j + 1, k % n);
                        return true;
                    }
                    if (d0 - (d(A, C) + d(B, E) + d(D, F)) > 1e-10) {
                        reverse_seg(tour.data, i + 1, j);
                        reverse_seg(tour.data, j + 1, k % n);
                        return true;
                    }
                }
            }
        }
        return false;
    }

    bool findBestNeighbor(const Solution& x, Solution& best) override {
        best = x;
        Solution tour = x;
        if (n <= 3000) {
            if (improve2optBest(tour)) { best = tour; return true; }
            if (improve3opt(tour)) { best = tour; return true; }
            return false;
        } else {
            if (improve2optFirst(tour)) { best = tour; return true; }
            return false;
        }
    }
};