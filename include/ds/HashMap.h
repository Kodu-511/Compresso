#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "LinkedList.h"

template <typename K, typename Enable = void>
struct Hasher;

template <typename K>
struct Hasher<K, typename std::enable_if<std::is_integral<K>::value>::type> {
    size_t operator()(const K& key) const {
        uint64_t x = static_cast<uint64_t>(key);
        x ^= x >> 33;
        x *= 0xff51afd7ed558ccdULL;
        x ^= x >> 33;
        x *= 0xc4ceb9fe1a85ec53ULL;
        x ^= x >> 33;
        return static_cast<size_t>(x);
    }
};

template <>
struct Hasher<std::string, void> {
    size_t operator()(const std::string& key) const {
        uint64_t h = 1469598103934665603ULL;
        for (size_t i = 0; i < key.size(); ++i) {
            h ^= static_cast<unsigned char>(key[i]);
            h *= 1099511628211ULL;
        }
        return static_cast<size_t>(h);
    }
};

template <typename K, typename V, typename Hash = Hasher<K>>
class HashMap {
    struct Node {
        K key;
        V value;
        Node* next;
        Node(const K& k, const V& v) : key(k), value(v), next(nullptr) {}
    };

public:
    explicit HashMap(size_t initialBuckets = 16, Hash hash = Hash())
        : buckets_(nullptr),
          bucketCount_(initialBuckets == 0 ? 16 : initialBuckets),
          size_(0),
          hash_(hash) {
        buckets_ = new Node*[bucketCount_]();
    }

    HashMap(const HashMap& other)
        : buckets_(nullptr), bucketCount_(other.bucketCount_), size_(0), hash_(other.hash_) {
        buckets_ = new Node*[bucketCount_]();
        try {
            other.forEach([this](const K& k, const V& v) { put(k, v); });
        } catch (...) {
            clear();
            delete[] buckets_;
            throw;
        }
    }

    HashMap(HashMap&& other) : HashMap() { swap(other); }

    HashMap& operator=(const HashMap& other) {
        if (this != &other) {
            HashMap copy(other);
            swap(copy);
        }
        return *this;
    }

    HashMap& operator=(HashMap&& other) noexcept {
        if (this != &other) swap(other);
        return *this;
    }

    ~HashMap() {
        clear();
        delete[] buckets_;
    }

    void swap(HashMap& other) noexcept {
        std::swap(buckets_, other.buckets_);
        std::swap(bucketCount_, other.bucketCount_);
        std::swap(size_, other.size_);
        std::swap(hash_, other.hash_);
    }

    void put(const K& key, const V& value) {
        Node* node = findNode(key);
        if (node != nullptr) {
            node->value = value;
        } else {
            insertNew(key, value);
        }
    }

    V& operator[](const K& key) {
        Node* node = findNode(key);
        if (node == nullptr) node = insertNew(key, V());
        return node->value;
    }

    V& get(const K& key) {
        Node* node = findNode(key);
        if (node == nullptr) throw std::out_of_range("HashMap key not found");
        return node->value;
    }

    const V& get(const K& key) const {
        Node* node = findNode(key);
        if (node == nullptr) throw std::out_of_range("HashMap key not found");
        return node->value;
    }

    V* find(const K& key) {
        Node* node = findNode(key);
        return node == nullptr ? nullptr : &node->value;
    }

    const V* find(const K& key) const {
        Node* node = findNode(key);
        return node == nullptr ? nullptr : &node->value;
    }

    bool contains(const K& key) const { return findNode(key) != nullptr; }

    bool remove(const K& key) {
        size_t index = hash_(key) % bucketCount_;
        Node* prev = nullptr;
        for (Node* n = buckets_[index]; n != nullptr; prev = n, n = n->next) {
            if (n->key == key) {
                if (prev == nullptr) {
                    buckets_[index] = n->next;
                } else {
                    prev->next = n->next;
                }
                delete n;
                --size_;
                return true;
            }
        }
        return false;
    }

    template <typename F>
    void forEach(F visit) const {
        for (size_t i = 0; i < bucketCount_; ++i) {
            for (Node* n = buckets_[i]; n != nullptr; n = n->next) {
                visit(n->key, n->value);
            }
        }
    }

    LinkedList<K> keys() const {
        LinkedList<K> result;
        forEach([&result](const K& k, const V&) { result.pushBack(k); });
        return result;
    }

    void clear() {
        for (size_t i = 0; i < bucketCount_; ++i) {
            Node* n = buckets_[i];
            while (n != nullptr) {
                Node* following = n->next;
                delete n;
                n = following;
            }
            buckets_[i] = nullptr;
        }
        size_ = 0;
    }

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    size_t bucketCount() const { return bucketCount_; }

private:
    Node** buckets_;
    size_t bucketCount_;
    size_t size_;
    Hash hash_;

    Node* findNode(const K& key) const {
        size_t index = hash_(key) % bucketCount_;
        for (Node* n = buckets_[index]; n != nullptr; n = n->next) {
            if (n->key == key) return n;
        }
        return nullptr;
    }

    Node* insertNew(const K& key, const V& value) {
        if ((size_ + 1) * 4 > bucketCount_ * 3) rehash(bucketCount_ * 2);
        Node* node = new Node(key, value);
        size_t index = hash_(key) % bucketCount_;
        node->next = buckets_[index];
        buckets_[index] = node;
        ++size_;
        return node;
    }

    void rehash(size_t newCount) {
        Node** fresh = new Node*[newCount]();
        for (size_t i = 0; i < bucketCount_; ++i) {
            Node* n = buckets_[i];
            while (n != nullptr) {
                Node* following = n->next;
                size_t index = hash_(n->key) % newCount;
                n->next = fresh[index];
                fresh[index] = n;
                n = following;
            }
        }
        delete[] buckets_;
        buckets_ = fresh;
        bucketCount_ = newCount;
    }
};