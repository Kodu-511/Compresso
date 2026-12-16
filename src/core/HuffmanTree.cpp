#include "core/HuffmanTree.h"

#include <stdexcept>

#include "ds/MinHeap.h"
#include "ds/Stack.h"
#include "utils/Sorting.h"

namespace {

struct SymbolLength {
    uint8_t length;
    uint8_t symbol;
    SymbolLength() : length(0), symbol(0) {}
};

struct SymbolLengthOrder {
    bool operator()(const SymbolLength& a, const SymbolLength& b) const {
        if (a.length != b.length) return a.length < b.length;
        return a.symbol < b.symbol;
    }
};

}

HuffmanTree::HuffmanTree() : decodeRoot_(nullptr) {
    for (int i = 0; i < 256; ++i) {
        lengths_[i] = 0;
        codes_[i] = 0;
    }
}

HuffmanTree::~HuffmanTree() { destroy(decodeRoot_); }

void HuffmanTree::reset() {
    destroy(decodeRoot_);
    decodeRoot_ = nullptr;
    for (int i = 0; i < 256; ++i) {
        lengths_[i] = 0;
        codes_[i] = 0;
    }
}

void HuffmanTree::destroy(Node* root) {
    if (root == nullptr) return;
    Stack<Node*> pending;
    pending.push(root);
    while (!pending.empty()) {
        Node* node = pending.pop();
        if (node->left != nullptr) pending.push(node->left);
        if (node->right != nullptr) pending.push(node->right);
        delete node;
    }
}

void HuffmanTree::buildFromFrequencies(const HashMap<uint8_t, uint32_t>& frequencies) {
    reset();

    MinHeap<Node*, NodeOrder> heap;
    frequencies.forEach([&heap](const uint8_t& symbol, const uint32_t& count) {
        if (count > 0) heap.push(new Node(symbol, count));
    });

    if (heap.empty()) return;

    if (heap.size() == 1) {
        Node* only = heap.pop();
        lengths_[only->symbol] = 1;
        delete only;
    } else {
        while (heap.size() > 1) {
            Node* first = heap.pop();
            Node* second = heap.pop();
            heap.push(new Node(first, second));
        }
        Node* root = heap.pop();

        Stack<Frame> pending;
        pending.push(Frame{root, 0});
        while (!pending.empty()) {
            Frame frame = pending.pop();
            if (frame.node->leaf) {
                if (frame.depth > MaxCodeLength) {
                    destroy(root);
                    throw std::runtime_error("Huffman code is too long");
                }
                lengths_[frame.node->symbol] = static_cast<uint8_t>(frame.depth);
            } else {
                pending.push(Frame{frame.node->left, frame.depth + 1});
                pending.push(Frame{frame.node->right, frame.depth + 1});
            }
        }
        destroy(root);
    }

    assignCanonicalCodes();
    buildDecodeTree();
}

void HuffmanTree::buildFromLengths(const uint8_t* lengths) {
    reset();

    uint64_t kraft = 0;
    for (int s = 0; s < 256; ++s) {
        if (lengths[s] > MaxCodeLength) throw std::runtime_error("invalid Huffman table");
        if (lengths[s] > 0) {
            kraft += 1ULL << (MaxCodeLength - lengths[s]);
            lengths_[s] = lengths[s];
        }
    }
    if (kraft > (1ULL << MaxCodeLength)) throw std::runtime_error("invalid Huffman table");

    assignCanonicalCodes();
    buildDecodeTree();
}

void HuffmanTree::assignCanonicalCodes() {
    SymbolLength items[256];
    size_t count = 0;
    for (int s = 0; s < 256; ++s) {
        if (lengths_[s] > 0) {
            items[count].length = lengths_[s];
            items[count].symbol = static_cast<uint8_t>(s);
            ++count;
        }
    }
    if (count == 0) return;

    heapSort(items, count, SymbolLengthOrder());

    uint32_t code = 0;
    for (size_t i = 0; i < count; ++i) {
        if (i > 0) code = (code + 1) << (items[i].length - items[i - 1].length);
        codes_[items[i].symbol] = code;
    }
}

void HuffmanTree::buildDecodeTree() {
    bool any = false;
    for (int s = 0; s < 256; ++s) {
        if (lengths_[s] > 0) any = true;
    }
    if (!any) return;

    decodeRoot_ = new Node();
    for (int s = 0; s < 256; ++s) {
        if (lengths_[s] == 0) continue;
        Node* current = decodeRoot_;
        for (int bit = lengths_[s] - 1; bit >= 0; --bit) {
            Node*& next = ((codes_[s] >> bit) & 1u) ? current->right : current->left;
            if (next == nullptr) next = new Node();
            current = next;
            if (current->leaf) throw std::runtime_error("invalid Huffman table");
        }
        if (current->left != nullptr || current->right != nullptr) {
            throw std::runtime_error("invalid Huffman table");
        }
        current->leaf = true;
        current->symbol = static_cast<uint8_t>(s);
    }
}

uint8_t HuffmanTree::decode(BitReader& reader) const {
    const Node* node = decodeRoot_;
    if (node == nullptr) throw std::runtime_error("empty Huffman table");
    while (!node->leaf) {
        node = reader.readBit() ? node->right : node->left;
        if (node == nullptr) throw std::runtime_error("corrupt compressed data");
    }
    return node->symbol;
}
