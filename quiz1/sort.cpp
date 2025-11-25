// sort.cpp
#include "algos.hpp"
#include <utility>  // for std::swap

// Partition helper for quicksort
static int partition(std::vector<int>& a, int left, int right) {
    int pivot = a[right];              // choose last element as pivot
    int i = left - 1;                  // place for smaller elements

    for (int j = left; j < right; ++j) {
        if (a[j] <= pivot) {
            ++i;
            std::swap(a[i], a[j]);
        }
    }
    std::swap(a[i + 1], a[right]);
    return i + 1;
}

void quicksort(std::vector<int>& a, int left, int right) {
    if (left >= right) return;

    int p = partition(a, left, right);
    quicksort(a, left, p - 1);
    quicksort(a, p + 1, right);
}

void quicksort(std::vector<int>& a) {
    if (a.empty()) return;
    quicksort(a, 0, static_cast<int>(a.size()) - 1);
}
