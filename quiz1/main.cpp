// main.cpp
#include "algos.hpp"
#include <iostream>
#include <vector>

void test_quicksort() {
    std::vector<int> v = {5, 1, 9, 3, 7, 2, 8};

    std::cout << "Before quicksort: ";
    for (int x : v) std::cout << x << " ";
    std::cout << "\n";

    quicksort(v);  // uses ex1.cpp

    std::cout << "After quicksort:  ";
    for (int x : v) std::cout << x << " ";
    std::cout << "\n\n";
}

void test_maxheap() {
    MaxHeap h;

    // EX2: test Add()
    int vals[] = {10, 4, 15, 20, 3, 18};
    for (int x : vals) {
        h.Add(x);
    }

    std::cout << "MaxHeap Top (should be 20): " << h.Top() << "\n";

    // EX3: test Pop()
    std::cout << "Popping all elements: ";
    while (!h.Empty()) {
        std::cout << h.Pop() << " ";
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=== Test quicksort (EX1) ===\n";
    test_quicksort();

    std::cout << "\n=== Test MaxHeap Add/Pop (EX2 & EX3) ===\n";
    test_maxheap();

    return 0;
}
