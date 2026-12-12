#pragma once

#include <cstdint>

#include "core/BitIO.h"
#include "ds/HashMap.h"

class HuffmanTree {
public:
    static const int MaxCodeLength = 32;

    HuffmanTree();
    ~HuffmanTree();
    HuffmanTree(const HuffmanTree&) = delete;
    HuffmanTree& operator=(const HuffmanTree&) = delete;

    void buildFromFrequencies(const HashMap<uint8_t, uint32_t>& frequencies);
    void buildFromLengths(const uint8_t* lengths);

    uint32_t code(uint8_t symbol) const { return codes_[symbol]; }
    uint8_t length(uint8_t symbol) const { return lengths_[symbol]; }
    const uint8_t* lengths() const { return lengths_; }

    uint8_t decode(BitReader& reader) const;

private:
    struct Node {
        uint64_t weight;
        uint8_t symbol;
        uint8_t smallest;
        bool leaf;
        Node* left;
        Node* right;

        Node() : weight(0), symbol(0), smallest(0), leaf(false), left(nullptr), right(nullptr) {}

        Node(uint8_t s, uint64_t w)
            : weight(w), symbol(s), smallest(s), leaf(true), left(nullptr), right(nullptr) {}

        Node(Node* l, Node* r)
            : weight(l->weight + r->weight),
              symbol(0),
              smallest(l->smallest < r->smallest ? l->smallest : r->smallest),
              leaf(false),
              left(l),
              right(r) {}
    };

    struct NodeOrder {
        bool operator()(const Node* a, const Node* b) const {
            if (a->weight != b->weight) return a->weight < b->weight;
            return a->smallest < b->smallest;
        }
    };

    struct Frame {
        Node* node;
        int depth;
    };

    Node* decodeRoot_;
    uint8_t lengths_[256];
    uint32_t codes_[256];

    void reset();
    void assignCanonicalCodes();
    void buildDecodeTree();
    static void destroy(Node* root);
};