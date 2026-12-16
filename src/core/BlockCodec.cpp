#include "core/BlockCodec.h"

#include <stdexcept>

#include "core/HuffmanTree.h"
#include "ds/HashMap.h"

namespace BlockCodec {

uint8_t encode(const uint8_t* data, size_t size, ByteBuffer& payload) {
    payload.clear();
    if (size == 0) return Stored;

    HashMap<uint8_t, uint32_t> frequencies;
    for (size_t i = 0; i < size; ++i) ++frequencies[data[i]];

    HuffmanTree tree;
    tree.buildFromFrequencies(frequencies);

    uint64_t bits = 0;
    frequencies.forEach([&bits, &tree](const uint8_t& symbol, const uint32_t& count) {
        bits += static_cast<uint64_t>(count) * tree.length(symbol);
    });

    uint64_t packedSize = TableSize + (bits + 7) / 8;
    if (packedSize >= size) {
        payload.append(data, size);
        return Stored;
    }

    payload.append(tree.lengths(), TableSize);
    BitWriter writer(payload);
    for (size_t i = 0; i < size; ++i) {
        writer.writeBits(tree.code(data[i]), tree.length(data[i]));
    }
    writer.flush();
    return Huffman;
}

void decode(uint8_t method, const uint8_t* payload, size_t payloadSize, size_t rawSize,
            ByteBuffer& out) {
    out.clear();

    if (method == Stored) {
        if (payloadSize != rawSize) throw std::runtime_error("corrupt stored block");
        out.append(payload, payloadSize);
        return;
    }

    if (method == Huffman) {
        if (payloadSize < TableSize) throw std::runtime_error("corrupt compressed block");
        HuffmanTree tree;
        tree.buildFromLengths(payload);
        BitReader reader(payload + TableSize, payloadSize - TableSize);
        out.reserve(rawSize);
        for (size_t i = 0; i < rawSize; ++i) out.pushBack(tree.decode(reader));
        return;
    }

    throw std::runtime_error("unknown block method");
}

}
