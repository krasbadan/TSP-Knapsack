#pragma once

struct Solution {
    int* data;
    int size;

    Solution() : data(nullptr), size(0) {}

    Solution(int n) : size(n) {
        data = new int[n];
    }

    Solution(const Solution& o) : size(o.size) {
        if (o.data) {
            data = new int[size];
            for (int i = 0; i < size; i++) data[i] = o.data[i];
        } else {
            data = nullptr;
        }
    }

    Solution& operator=(const Solution& o) {
        if (this != &o) {
            delete[] data;
            size = o.size;
            if (o.data) {
                data = new int[size];
                for (int i = 0; i < size; i++) data[i] = o.data[i];
            } else {
                data = nullptr;
            }
        }
        return *this;
    }

    ~Solution() { delete[] data; }

    int& operator[](int i) { return data[i]; }
    int operator[](int i) const { return data[i]; }
};