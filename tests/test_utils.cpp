#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

#include "ds/DynamicArray.h"
#include "ds/Graph.h"
#include "utils/CRC32.h"
#include "utils/FileUtils.h"
#include "utils/Sorting.h"

struct IntLess {
    bool operator()(int a, int b) const { return a < b; }
};

int main() {
    const char* sample = "123456789";
    assert(CRC32::compute(reinterpret_cast<const uint8_t*>(sample), 9) == 0xCBF43926u);
    assert(CRC32::compute(nullptr, 0) == 0);

    int byMerge[500];
    int byHeap[500];
    srand(3);
    for (int i = 0; i < 500; ++i) byMerge[i] = byHeap[i] = rand() % 100;
    mergeSort(byMerge, 500, IntLess());
    heapSort(byHeap, 500, IntLess());
    for (int i = 1; i < 500; ++i) assert(byMerge[i - 1] <= byMerge[i]);
    for (int i = 0; i < 500; ++i) assert(byMerge[i] == byHeap[i]);

    DynamicArray<int> d;
    for (int i = 0; i < 1000; ++i) d.pushBack(i);
    d.pushBack(d[0]);
    assert(d.size() == 1001 && d[1000] == 0 && d[999] == 999);
    DynamicArray<int> copy = d;
    copy.resize(5);
    assert(copy.size() == 5 && d.size() == 1001);
    copy.resize(8);
    assert(copy[7] == 0);
    DynamicArray<int> moved(std::move(copy));
    assert(moved.size() == 8 && copy.size() == 0);
    assert(d.popBack() == 0 && d.size() == 1000);

    Graph g(3);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    LinkedList<size_t> order;
    assert(g.topologicalSort(order) && order.size() == 3);

    const std::string path = "test_utils_tmp.bin";
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << "abcdefghij";
    }
    assert(FileUtils::fileSize(path) == 10);
    FileUtils::truncateFile(path, 4);
    assert(FileUtils::fileSize(path) == 4);
    FileUtils::removeFile(path);
    assert(FileUtils::kindOf(path) == FileUtils::Kind::Missing);
    bool threw = false;
    try {
        FileUtils::removeFile(path);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);

    std::cout << "utils OK\n";
    return 0;
}
