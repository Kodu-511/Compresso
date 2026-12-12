#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "LinkedList.h"
#include "Queue.h"
#include "Stack.h"

template <typename T>
class NaryTree {
public:
    struct Node {
        T data;
        Node* parent;
        LinkedList<Node*> children;
        Node(const T& d, Node* p) : data(d), parent(p) {}
    };

    NaryTree() : root_(nullptr), size_(0) {}

    NaryTree(const NaryTree&) = delete;
    NaryTree& operator=(const NaryTree&) = delete;

    NaryTree(NaryTree&& other) noexcept : root_(other.root_), size_(other.size_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }

    NaryTree& operator=(NaryTree&& other) noexcept {
        if (this != &other) {
            clear();
            root_ = other.root_;
            size_ = other.size_;
            other.root_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~NaryTree() { clear(); }

    Node* setRoot(const T& data) {
        clear();
        root_ = new Node(data, nullptr);
        size_ = 1;
        return root_;
    }

    Node* addChild(Node* parent, const T& data) {
        if (parent == nullptr) throw std::invalid_argument("parent is null");
        Node* child = new Node(data, parent);
        try {
            parent->children.pushBack(child);
        } catch (...) {
            delete child;
            throw;
        }
        ++size_;
        return child;
    }

    bool removeSubtree(Node* node) {
        if (node == nullptr) return false;
        if (node == root_) {
            clear();
            return true;
        }
        node->parent->children.removeValue(node);
        size_ -= destroySubtree(node);
        return true;
    }

    template <typename F>
    void preorder(F visit) const {
        if (root_ == nullptr) return;
        Stack<Node*> pending;
        pending.push(root_);
        while (!pending.empty()) {
            Node* n = pending.pop();
            visit(n);
            for (typename LinkedList<Node*>::Node* c = n->children.tailNode(); c != nullptr;
                 c = c->prev) {
                pending.push(c->data);
            }
        }
    }

    template <typename F>
    void levelOrder(F visit) const {
        if (root_ == nullptr) return;
        Queue<Node*> pending;
        pending.enqueue(root_);
        while (!pending.empty()) {
            Node* n = pending.dequeue();
            visit(n);
            for (Node* c : n->children) pending.enqueue(c);
        }
    }

    Node* find(const T& value) const {
        if (root_ == nullptr) return nullptr;
        Queue<Node*> pending;
        pending.enqueue(root_);
        while (!pending.empty()) {
            Node* n = pending.dequeue();
            if (n->data == value) return n;
            for (Node* c : n->children) pending.enqueue(c);
        }
        return nullptr;
    }

    LinkedList<T> pathTo(const Node* node) const {
        LinkedList<T> path;
        for (const Node* n = node; n != nullptr; n = n->parent) path.pushFront(n->data);
        return path;
    }

    size_t depthOf(const Node* node) const {
        size_t depth = 0;
        for (const Node* n = node; n != nullptr && n->parent != nullptr; n = n->parent) ++depth;
        return depth;
    }

    size_t levelCount() const {
        if (root_ == nullptr) return 0;
        Queue<Node*> pending;
        pending.enqueue(root_);
        size_t levels = 0;
        while (!pending.empty()) {
            size_t width = pending.size();
            ++levels;
            for (size_t i = 0; i < width; ++i) {
                Node* n = pending.dequeue();
                for (Node* c : n->children) pending.enqueue(c);
            }
        }
        return levels;
    }

    void clear() {
        if (root_ != nullptr) {
            destroySubtree(root_);
            root_ = nullptr;
        }
        size_ = 0;
    }

    Node* root() const { return root_; }
    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

private:
    Node* root_;
    size_t size_;

    size_t destroySubtree(Node* start) {
        size_t count = 0;
        Stack<Node*> pending;
        pending.push(start);
        while (!pending.empty()) {
            Node* n = pending.pop();
            for (Node* c : n->children) pending.push(c);
            delete n;
            ++count;
        }
        return count;
    }
};
