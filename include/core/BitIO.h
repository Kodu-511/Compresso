#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>

#include "ds/DynamicArray.h"

typedef DynamicArray<uint8_t> ByteBuffer;

class BitWriter {
public:
    explicit BitWriter(ByteBuffer& out) : out_(out), current_(0), filled_(0) {}

    void writeBits(uint32_t value, int count) {
        for (int i = count - 1; i >= 0; --i) {
            current_ = static_cast<uint8_t>((current_ << 1) | ((value >> i) & 1u));
            if (++filled_ == 8) {
                out_.pushBack(current_);
                current_ = 0;
                filled_ = 0;
            }
        }
    }

    void flush() {
        if (filled_ > 0) {
            out_.pushBack(static_cast<uint8_t>(current_ << (8 - filled_)));
            current_ = 0;
            filled_ = 0;
        }
    }

private:
    ByteBuffer& out_;
    uint8_t current_;
    int filled_;
};

class BitReader {
public:
    BitReader(const uint8_t* data, size_t size) : data_(data), size_(size), position_(0) {}

    int readBit() {
        if (position_ >= size_ * 8) throw std::runtime_error("compressed data ended unexpectedly");
        int bit = (data_[position_ >> 3] >> (7 - (position_ & 7))) & 1;
        ++position_;
        return bit;
    }

private:
    const uint8_t* data_;
    size_t size_;
    size_t position_;
};