// algos.hpp
#pragma once
#include <vector>

// ===== EXERCISE 1: quicksort =====
void quicksort(std::vector<int>& a);
void quicksort(std::vector<int>& a, int left, int right);

// ===== EXERCISE 2 & 3: max-heap =====
class MaxHeap {
public:
    MaxHeap() = default;

    // EX2: Add element to max-heap
    void Add(int value);

    // helper methods for testing
    bool Empty() const { return data_.empty(); }
    int Top() const;  // returns max element, no removal

    // EX3 (BONUS): remove max element and return it
    int Pop();  // remove and return max element

private:
    std::vector<int> data_;  // binary heap in array form

    void siftUp(std::size_t idx);
    void siftDown(std::size_t idx);
};

