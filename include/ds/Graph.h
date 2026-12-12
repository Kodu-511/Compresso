#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

#include "LinkedList.h"
#include "Queue.h"
#include "Stack.h"

class Graph {
public:
    explicit Graph(size_t vertices = 0) : adj_(nullptr), count_(0), capacity_(0), edgeCount_(0) {
        for (size_t i = 0; i < vertices; ++i) addVertex();
    }

    Graph(const Graph& other) : adj_(nullptr), count_(0), capacity_(0), edgeCount_(0) {
        if (other.count_ > 0) {
            adj_ = new LinkedList<size_t>[other.count_];
            try {
                for (size_t i = 0; i < other.count_; ++i) adj_[i] = other.adj_[i];
            } catch (...) {
                delete[] adj_;
                throw;
            }
            capacity_ = other.count_;
            count_ = other.count_;
            edgeCount_ = other.edgeCount_;
        }
    }

    Graph(Graph&& other) noexcept
        : adj_(other.adj_),
          count_(other.count_),
          capacity_(other.capacity_),
          edgeCount_(other.edgeCount_) {
        other.adj_ = nullptr;
        other.count_ = 0;
        other.capacity_ = 0;
        other.edgeCount_ = 0;
    }

    Graph& operator=(const Graph& other) {
        if (this != &other) {
            Graph copy(other);
            swap(copy);
        }
        return *this;
    }

    Graph& operator=(Graph&& other) noexcept {
        if (this != &other) swap(other);
        return *this;
    }

    ~Graph() { delete[] adj_; }

    void swap(Graph& other) noexcept {
        std::swap(adj_, other.adj_);
        std::swap(count_, other.count_);
        std::swap(capacity_, other.capacity_);
        std::swap(edgeCount_, other.edgeCount_);
    }

    size_t addVertex() {
        if (count_ == capacity_) {
            size_t newCapacity = capacity_ == 0 ? 4 : capacity_ * 2;
            LinkedList<size_t>* fresh = new LinkedList<size_t>[newCapacity];
            for (size_t i = 0; i < count_; ++i) fresh[i] = std::move(adj_[i]);
            delete[] adj_;
            adj_ = fresh;
            capacity_ = newCapacity;
        }
        return count_++;
    }

    bool addEdge(size_t from, size_t to) {
        checkVertex(from);
        checkVertex(to);
        if (adj_[from].contains(to)) return false;
        adj_[from].pushBack(to);
        ++edgeCount_;
        return true;
    }

    bool removeEdge(size_t from, size_t to) {
        checkVertex(from);
        checkVertex(to);
        if (!adj_[from].removeValue(to)) return false;
        --edgeCount_;
        return true;
    }

    bool hasEdge(size_t from, size_t to) const {
        checkVertex(from);
        checkVertex(to);
        return adj_[from].contains(to);
    }

    const LinkedList<size_t>& neighbors(size_t vertex) const {
        checkVertex(vertex);
        return adj_[vertex];
    }

    template <typename F>
    void bfs(size_t start, F visit) const {
        checkVertex(start);
        std::unique_ptr<bool[]> seen(new bool[count_]());
        Queue<size_t> pending;
        seen[start] = true;
        pending.enqueue(start);
        while (!pending.empty()) {
            size_t v = pending.dequeue();
            visit(v);
            for (size_t next : adj_[v]) {
                if (!seen[next]) {
                    seen[next] = true;
                    pending.enqueue(next);
                }
            }
        }
    }

    template <typename F>
    void dfs(size_t start, F visit) const {
        checkVertex(start);
        std::unique_ptr<bool[]> seen(new bool[count_]());
        Stack<size_t> pending;
        pending.push(start);
        while (!pending.empty()) {
            size_t v = pending.pop();
            if (seen[v]) continue;
            seen[v] = true;
            visit(v);
            for (const LinkedList<size_t>::Node* e = adj_[v].tailNode(); e != nullptr;
                 e = e->prev) {
                if (!seen[e->data]) pending.push(e->data);
            }
        }
    }

    bool topologicalSort(LinkedList<size_t>& order) const {
        order.clear();
        std::unique_ptr<size_t[]> indegree(new size_t[count_]());
        for (size_t u = 0; u < count_; ++u) {
            for (size_t v : adj_[u]) ++indegree[v];
        }
        Queue<size_t> ready;
        for (size_t u = 0; u < count_; ++u) {
            if (indegree[u] == 0) ready.enqueue(u);
        }
        while (!ready.empty()) {
            size_t u = ready.dequeue();
            order.pushBack(u);
            for (size_t v : adj_[u]) {
                if (--indegree[v] == 0) ready.enqueue(v);
            }
        }
        return order.size() == count_;
    }

    bool hasCycle() const {
        LinkedList<size_t> order;
        return !topologicalSort(order);
    }

    size_t vertexCount() const { return count_; }
    size_t edgeCount() const { return edgeCount_; }

private:
    LinkedList<size_t>* adj_;
    size_t count_;
    size_t capacity_;
    size_t edgeCount_;

    void checkVertex(size_t v) const {
        if (v >= count_) throw std::out_of_range("Graph vertex out of range");
    }
};
