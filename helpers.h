#pragma once
#include <random>

inline void myswap(int& a, int& b) { int t = a; a = b; b = t; }

inline void reverse_seg(int* arr, int l, int r) {
    while (l < r) { myswap(arr[l], arr[r]); l++; r--; }
}

inline void shuffle_arr(int* arr, int n, std::mt19937& rng) {
    for (int i = n - 1; i > 0; i--) {
        std::uniform_int_distribution<int> dist(0, i);
        int j = dist(rng);
        myswap(arr[i], arr[j]);
    }
}