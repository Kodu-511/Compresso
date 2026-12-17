#include <cassert>
#include <cstdlib>
#include <iostream>

#include "core/BitIO.h"
#include "core/BlockCodec.h"
#include "core/HuffmanTree.h"
#include "ds/HashMap.h"

static void roundTrip(const ByteBuffer& input) {
    ByteBuffer payload;
    ByteBuffer output;
    uint8_t method = BlockCodec::encode(input.data(), input.size(), payload);
    BlockCodec::decode(method, payload.data(), payload.size(), input.size(), output);
    assert(output.size() == input.size());
    for (size_t i = 0; i < input.size(); ++i) assert(input[i] == output[i]);
}

int main() {
    srand(7);

    size_t sizes[] = {1, 2, 3, 10, 255, 256, 257, 1000, 65536};
    for (size_t n : sizes) {
        ByteBuffer random;
        ByteBuffer fewSymbols;
        ByteBuffer oneSymbol;
        for (size_t i = 0; i < n; ++i) {
            random.pushBack(static_cast<uint8_t>(rand()));
            fewSymbols.pushBack(static_cast<uint8_t>(rand() % 3));
            oneSymbol.pushBack(7);
        }
        roundTrip(random);
        roundTrip(fewSymbols);
        roundTrip(oneSymbol);
    }

    ByteBuffer skewed;
    size_t a = 1;
    size_t b = 1;
    for (int symbol = 0; symbol < 24 && skewed.size() < 65000; ++symbol) {
        for (size_t i = 0; i < a; ++i) skewed.pushBack(static_cast<uint8_t>(symbol));
        size_t next = a + b;
        a = b;
        b = next;
    }
    roundTrip(skewed);

    HashMap<uint8_t, uint32_t> frequencies;
    for (size_t i = 0; i < skewed.size(); ++i) ++frequencies[skewed[i]];
    HuffmanTree skewedTree;
    skewedTree.buildFromFrequencies(frequencies);
    uint64_t kraft = 0;
    for (int s = 0; s < 256; ++s) {
        if (skewedTree.length(static_cast<uint8_t>(s)) > 0) {
            kraft += 1ULL << (32 - skewedTree.length(static_cast<uint8_t>(s)));
        }
    }
    assert(kraft == (1ULL << 32));

    HashMap<uint8_t, uint32_t> small;
    for (int i = 0; i < 3; ++i) ++small['a'];
    for (int i = 0; i < 2; ++i) ++small['b'];
    ++small['c'];
    HuffmanTree smallTree;
    smallTree.buildFromFrequencies(small);
    assert(smallTree.length('a') < smallTree.length('c'));

    for (int trial = 0; trial < 3000; ++trial) {
        ByteBuffer garbage;
        size_t n = 256 + rand() % 200;
        for (size_t i = 0; i < n; ++i) {
            garbage.pushBack(static_cast<uint8_t>(trial % 2 ? rand() % 4 : rand()));
        }
        ByteBuffer output;
        try {
            BlockCodec::decode(BlockCodec::Huffman, garbage.data(), garbage.size(), 500, output);
        } catch (const std::exception&) {
        }
    }

    ByteBuffer unused;
    bool rejected = false;
    try {
        BlockCodec::decode(9, nullptr, 0, 0, unused);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    assert(rejected);

    ByteBuffer bits;
    BitWriter writer(bits);
    writer.writeBits(5, 3);
    writer.writeBits(1, 1);
    writer.writeBits(0xABCD, 16);
    writer.flush();
    BitReader reader(bits.data(), bits.size());
    int value = 0;
    for (int i = 0; i < 3; ++i) value = value * 2 + reader.readBit();
    assert(value == 5);
    assert(reader.readBit() == 1);
    value = 0;
    for (int i = 0; i < 16; ++i) value = value * 2 + reader.readBit();
    assert(value == 0xABCD);

    std::cout << "codec OK\n";
    return 0;
}
