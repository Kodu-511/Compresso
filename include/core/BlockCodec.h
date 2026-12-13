#pragma once

#include <cstddef>
#include <cstdint>

#include "core/BitIO.h"

namespace BlockCodec {

const uint8_t Stored = 0;
const uint8_t Huffman = 1;
const size_t TableSize = 256;

uint8_t encode(const uint8_t* data, size_t size, ByteBuffer& payload);

void decode(uint8_t method, const uint8_t* payload, size_t payloadSize, size_t rawSize,
            ByteBuffer& out);

}