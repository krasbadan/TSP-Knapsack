#pragma once
#include "task.h"
#include <iostream>

class Solver {
public:
    Task* task;
    Solver(Task* t) : task(t) {}

    Solution solve() {
        Solution x = task->random();
        double xf = task->f(x);
        std::cout << "Initial f = " << xf << "\n";

        int iter = 0; int max_iter = 10000; bool found = true;
        while (iter < max_iter && found) {
            Solution best;
            found = false;
            if (task->findBestNeighbor(x, best)) {
                found = true;
                x = best;
                xf = task->f(x);
                iter++;
                if (iter % 100 == 0)
                    std::cout << "  iter " << iter << ", f = " << xf << "\n";
            }
        }
        std::cout << "Converged after " << iter << " iters, f = " << xf << "\n";
        return x;
    }
};