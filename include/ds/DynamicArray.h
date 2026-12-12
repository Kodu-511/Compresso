#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

template <typename T>
class DynamicArray {
public:
    DynamicArray() : data_(nullptr), size_(0), capacity_(0) {}

    explicit DynamicArray(size_t count) : data_(nullptr), size_(0), capacity_(0) { resize(count); }

    DynamicArray(const DynamicArray& other) : data_(nullptr), size_(0), capacity_(0) {
        if (other.size_ > 0) {
            data_ = new T[other.size_]();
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

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            DynamicArray copy(other);
            swap(copy);
        }
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this != &other) swap(other);
        return *this;
    }

    ~DynamicArray() { delete[] data_; }

    void swap(DynamicArray& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    void pushBack(const T& value) {
        if (size_ == capacity_) {
            T copy(value);
            grow();
            data_[size_++] = std::move(copy);
        } else {
            data_[size_++] = value;
        }
    }

    void pushBack(T&& value) {
        if (size_ == capacity_) grow();
        data_[size_++] = std::move(value);
    }

    void append(const T* items, size_t count) {
        reserve(size_ + count);
        for (size_t i = 0; i < count; ++i) data_[size_ + i] = items[i];
        size_ += count;
    }

    T popBack() {
        if (size_ == 0) throw std::out_of_range("DynamicArray is empty");
        return std::move(data_[--size_]);
    }

    T& back() {
        if (size_ == 0) throw std::out_of_range("DynamicArray is empty");
        return data_[size_ - 1];
    }

    const T& back() const {
        if (size_ == 0) throw std::out_of_range("DynamicArray is empty");
        return data_[size_ - 1];
    }

    T& at(size_t index) {
        if (index >= size_) throw std::out_of_range("DynamicArray index out of range");
        return data_[index];
    }

    const T& at(size_t index) const {
        if (index >= size_) throw std::out_of_range("DynamicArray index out of range");
        return data_[index];
    }

    T& operator[](size_t index) { return data_[index]; }
    const T& operator[](size_t index) const { return data_[index]; }

    void reserve(size_t newCapacity) {
        if (newCapacity <= capacity_) return;
        T* fresh = new T[newCapacity]();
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

    void resize(size_t count) {
        if (count > capacity_) reserve(count > capacity_ * 2 ? count : capacity_ * 2);
        for (size_t i = size_; i < count; ++i) data_[i] = T();
        size_ = count;
    }

    void clear() { size_ = 0; }

    T* data() { return data_; }
    const T* data() const { return data_; }
    size_t size() const { return size_; }
    size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

private:
    T* data_;
    size_t size_;
    size_t capacity_;

    void grow() { reserve(capacity_ == 0 ? 8 : capacity_ * 2); }
};