#pragma once

#include <cstddef>
#include <memory>
#include <utility>

#include "ds/MinHeap.h"

namespace sorting_detail {

template <typename T, typename Compare>
void mergeRange(T* items, T* temp, size_t left, size_t right, Compare less) {
    if (right - left < 2) return;
    size_t mid = left + (right - left) / 2;
    mergeRange(items, temp, left, mid, less);
    mergeRange(items, temp, mid, right, less);
    size_t i = left;
    size_t j = mid;
    size_t k = left;
    while (i < mid && j < right) {
        if (less(items[j], items[i])) {
            temp[k++] = std::move(items[j++]);
        } else {
            temp[k++] = std::move(items[i++]);
        }
    }
    while (i < mid) temp[k++] = std::move(items[i++]);
    while (j < right) temp[k++] = std::move(items[j++]);
    for (size_t x = left; x < right; ++x) items[x] = std::move(temp[x]);
}

}

template <typename T, typename Compare>
void mergeSort(T* items, size_t count, Compare less) {
    if (count < 2) return;
    std::unique_ptr<T[]> temp(new T[count]);
    sorting_detail::mergeRange(items, temp.get(), 0, count, less);
}

template <typename T, typename Compare>
void heapSort(T* items, size_t count, Compare less) {
    if (count < 2) return;
    MinHeap<T, Compare> heap(less);
    for (size_t i = 0; i < count; ++i) heap.push(items[i]);
    for (size_t i = 0; i < count; ++i) items[i] = heap.pop();
}