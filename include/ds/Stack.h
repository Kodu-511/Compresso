#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "LinkedList.h"

template <typename T>
class Stack {
public:
    void push(const T& value) { list_.pushFront(value); }
    void push(T&& value) { list_.pushFront(std::move(value)); }

    T pop() {
        if (list_.empty()) throw std::out_of_range("Stack is empty");
        return list_.popFront();
    }

    T& top() {
        if (list_.empty()) throw std::out_of_range("Stack is empty");
        return list_.front();
    }

    const T& top() const {
        if (list_.empty()) throw std::out_of_range("Stack is empty");
        return list_.front();
    }

    size_t size() const { return list_.size(); }
    bool empty() const { return list_.empty(); }
    void clear() { list_.clear(); }

private:
    LinkedList<T> list_;
};