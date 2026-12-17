#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include "ds/Graph.h"
#include "ds/HashMap.h"
#include "ds/LinkedList.h"
#include "ds/MinHeap.h"
#include "ds/NaryTree.h"
#include "ds/Queue.h"
#include "ds/Stack.h"

struct Item { int w; int id; };
struct ItemCmp { bool operator()(const Item* a, const Item* b) const { return a->w < b->w; } };

int main() {
    LinkedList<int> l;
    for (int i = 0; i < 5; ++i) l.pushBack(i);
    l.pushFront(-1);
    l.insertAt(3, 99);
    assert(l.size() == 7 && l.at(3) == 99 && l.at(0) == -1 && l.at(6) == 4);
    assert(l.removeAt(3) == 99);
    assert(l.removeValue(2) && !l.removeValue(2) && l.contains(3));
    l.reverse();
    assert(l.front() == 4 && l.back() == -1);
    LinkedList<int> c = l;
    LinkedList<int> m = std::move(c);
    assert(m.size() == l.size() && c.empty());
    int sum = 0;
    for (int v : m) sum += v;
    assert(sum == 4 + 3 + 1 + 0 - 1);
    const LinkedList<int>& cl = m;
    for (int v : cl) sum += v;
    assert(l.popFront() == 4 && l.popBack() == -1);
    while (!l.empty()) l.popBack();
    try { l.popFront(); assert(false); } catch (const std::out_of_range&) {}
    l = m;
    m.clear();
    assert(l.size() == 5);

    Stack<int> s;
    for (int i = 0; i < 100; ++i) s.push(i);
    for (int i = 99; i >= 0; --i) assert(s.pop() == i);
    try { s.pop(); assert(false); } catch (const std::out_of_range&) {}

    Queue<std::string> q;
    q.enqueue("a"); q.enqueue("b"); q.enqueue(std::string("c"));
    assert(q.front() == "a" && q.back() == "c" && q.dequeue() == "a" && q.dequeue() == "b");

    MinHeap<int> h;
    srand(1);
    int arr[1000];
    for (int i = 0; i < 1000; ++i) { arr[i] = rand() % 500; h.push(arr[i]); }
    MinHeap<int> h2 = h;
    int prev = -1;
    for (int i = 0; i < 1000; ++i) { int v = h.pop(); assert(v >= prev); prev = v; }
    assert(h.empty() && h2.size() == 1000 && h2.top() <= 500);
    try { h.pop(); assert(false); } catch (const std::out_of_range&) {}
    MinHeap<Item*, ItemCmp> hp;
    Item items[4] = {{5,0},{1,1},{3,2},{2,3}};
    for (auto& it : items) hp.push(&it);
    assert(hp.pop()->w == 1 && hp.pop()->w == 2);
    MinHeap<Item*, ItemCmp> hm = std::move(hp);
    assert(hm.size() == 2 && hp.size() == 0);
    hp.push(&items[0]);
    assert(hp.size() == 1);

    HashMap<uint8_t, int> f;
    for (int i = 0; i < 20000; ++i) ++f[static_cast<uint8_t>(i % 256)];
    assert(f.size() == 256 && f.get(255) == 20000 / 256 + (255 < 20000 % 256 ? 1 : 0));
    HashMap<std::string, int> sm;
    for (int i = 0; i < 5000; ++i) sm.put("k" + std::to_string(i), i);
    for (int i = 0; i < 5000; ++i) assert(sm.get("k" + std::to_string(i)) == i);
    assert(sm.remove("k10") && !sm.remove("k10") && !sm.contains("k10") && sm.find("k11") != nullptr);
    sm.put("k11", 7);
    assert(sm.get("k11") == 7 && sm.size() == 4999);
    HashMap<std::string, int> sc = sm;
    HashMap<std::string, int> sv = std::move(sm);
    assert(sc.size() == 4999 && sv.size() == 4999 && sm.size() == 0);
    sm.put("x", 1);
    assert(sm.get("x") == 1);
    assert(sc.keys().size() == 4999);
    try { sc.get("nope"); assert(false); } catch (const std::out_of_range&) {}
    sc = sv;
    sc.clear();
    assert(sc.empty());
    HashMap<int, int> neg;
    neg.put(-5, 1); neg.put(5, 2);
    assert(neg.get(-5) == 1 && neg.get(5) == 2);

    NaryTree<std::string> t;
    auto* r = t.setRoot("root");
    auto* a = t.addChild(r, "a");
    auto* b = t.addChild(r, "b");
    auto* a1 = t.addChild(a, "a1");
    t.addChild(a, "a2");
    t.addChild(b, "b1");
    assert(t.size() == 6 && t.levelCount() == 3 && t.depthOf(a1) == 2);
    std::string pre, lvl;
    t.preorder([&](NaryTree<std::string>::Node* n) { pre += n->data + ","; });
    t.levelOrder([&](NaryTree<std::string>::Node* n) { lvl += n->data + ","; });
    assert(pre == "root,a,a1,a2,b,b1,");
    assert(lvl == "root,a,b,a1,a2,b1,");
    assert(t.find("b1") != nullptr && t.find("zz") == nullptr);
    LinkedList<std::string> p = t.pathTo(a1);
    assert(p.size() == 3 && p.at(0) == "root" && p.at(2) == "a1");
    assert(t.removeSubtree(a) && t.size() == 3 && t.find("a1") == nullptr);
    NaryTree<std::string> t2 = std::move(t);
    assert(t2.size() == 3 && t.empty());
    assert(t2.removeSubtree(t2.root()) && t2.empty() && t2.levelCount() == 0);

    Graph g(5);
    g.addEdge(0, 1); g.addEdge(0, 2); g.addEdge(1, 3); g.addEdge(2, 3);
    size_t v = g.addVertex();
    assert(v == 5 && g.vertexCount() == 6 && g.edgeCount() == 4);
    g.addEdge(3, 4);
    std::string bo, dof;
    g.bfs(0, [&](size_t x) { bo += std::to_string(x); });
    g.dfs(0, [&](size_t x) { dof += std::to_string(x); });
    assert(bo == "01234" && dof == "01342");
    LinkedList<size_t> ord;
    assert(g.topologicalSort(ord) && ord.size() == 6 && !g.hasCycle());
    Graph g2 = g;
    g2.addEdge(4, 0);
    assert(g2.hasCycle() && !g.hasCycle());
    assert(g2.removeEdge(4, 0) && !g2.hasCycle());
    Graph g3(2);
    g3.addEdge(0, 0);
    assert(g3.hasCycle());
    Graph g4 = std::move(g2);
    assert(g4.vertexCount() == 6 && g2.vertexCount() == 0);
    Graph e;
    assert(!e.hasCycle());
    for (int i = 0; i < 100; ++i) e.addVertex();
    try { e.addEdge(0, 100); assert(false); } catch (const std::out_of_range&) {}
    std::cout << "data structures OK\n";
}
