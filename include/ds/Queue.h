#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "LinkedList.h"

template <typename T>
class Queue {
public:
    void enqueue(const T& value) { list_.pushBack(value); }
    void enqueue(T&& value) { list_.pushBack(std::move(value)); }

    T dequeue() {
        if (list_.empty()) throw std::out_of_range("Queue is empty");
        return list_.popFront();
    }

    T& front() {
        if (list_.empty()) throw std::out_of_range("Queue is empty");
        return list_.front();
    }

    const T& front() const {
        if (list_.empty()) throw std::out_of_range("Queue is empty");
        return list_.front();
    }

    T& back() {
        if (list_.empty()) throw std::out_of_range("Queue is empty");
        return list_.back();
    }

    const T& back() const {
        if (list_.empty()) throw std::out_of_range("Queue is empty");
        return list_.back();
    }

    size_t size() const { return list_.size(); }
    bool empty() const { return list_.empty(); }
    void clear() { list_.clear(); }

private:
    LinkedList<T> list_;
};