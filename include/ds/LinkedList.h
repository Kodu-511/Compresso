
#pragma once
 
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>
 
template <typename T>
class LinkedList {
public:
    struct Node {
        T data;
        Node* prev;
        Node* next;
        explicit Node(const T& d) : data(d), prev(nullptr), next(nullptr) {}
        explicit Node(T&& d) : data(std::move(d)), prev(nullptr), next(nullptr) {}
    };
 
    template <bool Const>
    class IteratorBase {
        using NodePtr = typename std::conditional<Const, const Node*, Node*>::type;
        using Ref = typename std::conditional<Const, const T&, T&>::type;
        using Ptr = typename std::conditional<Const, const T*, T*>::type;
        NodePtr cur_;
 
    public:
        explicit IteratorBase(NodePtr cur) : cur_(cur) {}
        Ref operator*() const { return cur_->data; }
        Ptr operator->() const { return &cur_->data; }
        IteratorBase& operator++() {
            cur_ = cur_->next;
            return *this;
        }
        bool operator==(const IteratorBase& other) const { return cur_ == other.cur_; }
        bool operator!=(const IteratorBase& other) const { return cur_ != other.cur_; }
    };
 
    using iterator = IteratorBase<false>;
    using const_iterator = IteratorBase<true>;
 
    LinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}
 
    LinkedList(const LinkedList& other) : head_(nullptr), tail_(nullptr), size_(0) {
        try {
            for (const Node* n = other.head_; n != nullptr; n = n->next) {
                pushBack(n->data);
            }
        } catch (...) {
            clear();
            throw;
        }
    }
 
    LinkedList(LinkedList&& other) noexcept
        : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }
 
    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) {
            LinkedList copy(other);
            swap(copy);
        }
        return *this;
    }
 
    LinkedList& operator=(LinkedList&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = other.head_;
            tail_ = other.tail_;
            size_ = other.size_;
            other.head_ = nullptr;
            other.tail_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }
 
    ~LinkedList() { clear(); }
 
    void swap(LinkedList& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }
 
    void pushFront(const T& value) { linkFront(new Node(value)); }
    void pushFront(T&& value) { linkFront(new Node(std::move(value))); }
    void pushBack(const T& value) { linkBack(new Node(value)); }
    void pushBack(T&& value) { linkBack(new Node(std::move(value))); }
 
    T popFront() {
        if (head_ == nullptr) throw std::out_of_range("LinkedList is empty");
        return removeNode(head_);
    }
 
    T popBack() {
        if (tail_ == nullptr) throw std::out_of_range("LinkedList is empty");
        return removeNode(tail_);
    }
 
    T& front() {
        if (head_ == nullptr) throw std::out_of_range("LinkedList is empty");
        return head_->data;
    }
 
    const T& front() const {
        if (head_ == nullptr) throw std::out_of_range("LinkedList is empty");
        return head_->data;
    }
 
    T& back() {
        if (tail_ == nullptr) throw std::out_of_range("LinkedList is empty");
        return tail_->data;
    }
 
    const T& back() const {
        if (tail_ == nullptr) throw std::out_of_range("LinkedList is empty");
        return tail_->data;
    }
 
    T& at(size_t index) {
        if (index >= size_) throw std::out_of_range("LinkedList index out of range");
        return nodeAt(index)->data;
    }
 
    const T& at(size_t index) const {
        if (index >= size_) throw std::out_of_range("LinkedList index out of range");
        return nodeAt(index)->data;
    }
 
    void insertAt(size_t index, const T& value) {
        if (index > size_) throw std::out_of_range("LinkedList index out of range");
        if (index == 0) {
            pushFront(value);
            return;
        }
        if (index == size_) {
            pushBack(value);
            return;
        }
        Node* after = nodeAt(index);
        Node* fresh = new Node(value);
        fresh->prev = after->prev;
        fresh->next = after;
        after->prev->next = fresh;
        after->prev = fresh;
        ++size_;
    }
 
    T removeAt(size_t index) {
        if (index >= size_) throw std::out_of_range("LinkedList index out of range");
        return removeNode(nodeAt(index));
    }
 
    bool removeValue(const T& value) {
        for (Node* n = head_; n != nullptr; n = n->next) {
            if (n->data == value) {
                removeNode(n);
                return true;
            }
        }
        return false;
    }
 
    bool contains(const T& value) const {
        for (const Node* n = head_; n != nullptr; n = n->next) {
            if (n->data == value) return true;
        }
        return false;
    }
 
    void reverse() {
        Node* n = head_;
        while (n != nullptr) {
            Node* following = n->next;
            std::swap(n->prev, n->next);
            n = following;
        }
        std::swap(head_, tail_);
    }
 
    void clear() {
        Node* n = head_;
        while (n != nullptr) {
            Node* following = n->next;
            delete n;
            n = following;
        }
        head_ = nullptr;
        tail_ = nullptr;
        size_ = 0;
    }
 
    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
 
    Node* headNode() { return head_; }
    const Node* headNode() const { return head_; }
    Node* tailNode() { return tail_; }
    const Node* tailNode() const { return tail_; }
 
    iterator begin() { return iterator(head_); }
    iterator end() { return iterator(nullptr); }
    const_iterator begin() const { return const_iterator(head_); }
    const_iterator end() const { return const_iterator(nullptr); }
 
private:
    Node* head_;
    Node* tail_;
    size_t size_;
 
    void linkFront(Node* node) {
        node->next = head_;
        if (head_ != nullptr) {
            head_->prev = node;
        } else {
            tail_ = node;
        }
        head_ = node;
        ++size_;
    }
 
    void linkBack(Node* node) {
        node->prev = tail_;
        if (tail_ != nullptr) {
            tail_->next = node;
        } else {
            head_ = node;
        }
        tail_ = node;
        ++size_;
    }
 
    T removeNode(Node* node) {
        if (node->prev != nullptr) {
            node->prev->next = node->next;
        } else {
            head_ = node->next;
        }
        if (node->next != nullptr) {
            node->next->prev = node->prev;
        } else {
            tail_ = node->prev;
        }
        --size_;
        T value = std::move(node->data);
        delete node;
        return value;
    }
 
    Node* nodeAt(size_t index) const {
        Node* n;
        if (index < size_ / 2) {
            n = head_;
            for (size_t i = 0; i < index; ++i) n = n->next;
        } else {
            n = tail_;
            for (size_t i = size_ - 1; i > index; --i) n = n->prev;
        }
        return n;
    }
};
 

