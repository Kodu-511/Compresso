#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

template <typename T>
struct Less {
    bool operator()(const T& a, const T& b) const { return a < b; }
};

template <typename T, typename Compare = Less<T>>
class MinHeap {
public:
    explicit MinHeap(Compare cmp = Compare())
        : data_(nullptr), capacity_(0), size_(0), cmp_(cmp) {}

    MinHeap(const MinHeap& other)
        : data_(nullptr), capacity_(0), size_(0), cmp_(other.cmp_) {
        if (other.size_ > 0) {
            data_ = new T[other.size_];
            try {
                for (size_t i = 0; i < other.size_; ++i) data_[i] = other.data_[i];
            } catch (...) {
                delete[] data_;
                throw;
            }
            capacity_ = other.size_;
            size_ = other.size_;
        }
    }

    MinHeap(MinHeap&& other) noexcept
        : data_(other.data_), capacity_(other.capacity_), size_(other.size_), cmp_(other.cmp_) {
        other.data_ = nullptr;
        other.capacity_ = 0;
        other.size_ = 0;
    }

    MinHeap& operator=(const MinHeap& other) {
        if (this != &other) {
            MinHeap copy(other);
            swap(copy);
        }
        return *this;
    }

    MinHeap& operator=(MinHeap&& other) noexcept {
        if (this != &other) swap(other);
        return *this;
    }

    ~MinHeap() { delete[] data_; }

    void swap(MinHeap& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(capacity_, other.capacity_);
        std::swap(size_, other.size_);
        std::swap(cmp_, other.cmp_);
    }

    void push(const T& value) {
        growIfFull();
        data_[size_] = value;
        siftUp(size_);
        ++size_;
    }

    void push(T&& value) {
        growIfFull();
        data_[size_] = std::move(value);
        siftUp(size_);
        ++size_;
    }

    T pop() {
        if (size_ == 0) throw std::out_of_range("MinHeap is empty");
        T result = std::move(data_[0]);
        --size_;
        if (size_ > 0) {
            data_[0] = std::move(data_[size_]);
            siftDown(0);
        }
        return result;
    }

    const T& top() const {
        if (size_ == 0) throw std::out_of_range("MinHeap is empty");
        return data_[0];
    }

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    void clear() { size_ = 0; }

private:
    T* data_;
    size_t capacity_;
    size_t size_;
    Compare cmp_;

    void growIfFull() {
        if (size_ < capacity_) return;
        size_t newCapacity = capacity_ == 0 ? 8 : capacity_ * 2;
        T* fresh = new T[newCapacity];
        try {
            for (size_t i = 0; i < size_; ++i) fresh[i] = std::move(data_[i]);
        } catch (...) {
            delete[] fresh;
            throw;
        }
        delete[] data_;
        data_ = fresh;
        capacity_ = newCapacity;
    }

    void siftUp(size_t i) {
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (!cmp_(data_[i], data_[parent])) break;
            std::swap(data_[i], data_[parent]);
            i = parent;
        }
    }

    void siftDown(size_t i) {
        while (true) {
            size_t left = 2 * i + 1;
            size_t right = left + 1;
            size_t smallest = i;
            if (left < size_ && cmp_(data_[left], data_[smallest])) smallest = left;
            if (right < size_ && cmp_(data_[right], data_[smallest])) smallest = right;
            if (smallest == i) break;
            std::swap(data_[i], data_[smallest]);
            i = smallest;
        }
    }
};