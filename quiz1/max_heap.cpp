// max_heap.cpp
#include "algos.hpp"
#include <stdexcept>  // for std::runtime_error
#include <utility>    // for std::swap

// ===== Helpers =====
void MaxHeap::siftUp(std::size_t idx) {
    while (idx > 0) {
        std::size_t parent = (idx - 1) / 2;
        if (data_[idx] <= data_[parent]) break;
        std::swap(data_[idx], data_[parent]);
        idx = parent;
    }
}

void MaxHeap::siftDown(std::size_t idx) {
    std::size_t n = data_.size();
    while (true) {
        std::size_t left  = 2 * idx + 1;
        std::size_t right = 2 * idx + 2;
        std::size_t largest = idx;

        if (left < n && data_[left] > data_[largest]) {
            largest = left;
        }
        if (right < n && data_[right] > data_[largest]) {
            largest = right;
        }
        if (largest == idx) break;

        std::swap(data_[idx], data_[largest]);
        idx = largest;
    }
}

// ===== EX2: Add() =====
void MaxHeap::Add(int value) {
    data_.push_back(value);
    siftUp(data_.size() - 1);
}

// helper: Top()
int MaxHeap::Top() const {
    if (data_.empty()) {
        throw std::runtime_error("Top() called on empty heap");
    }
    return data_.front();
}

// ===== EX3: Pop() – remove max element =====
int MaxHeap::Pop() {
    if (data_.empty()) {
        throw std::runtime_error("Pop() called on empty heap");
    }

    int maxVal = data_.front();
    data_[0] = data_.back();
    data_.pop_back();

    if (!data_.empty()) {
        siftDown(0);
    }

    return maxVal;
}
