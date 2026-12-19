#ifndef BINOMIAL_HEAP_H
#define BINOMIAL_HEAP_H

#include <stdexcept>
#include <vector>
#include <string>
#include <cstdint>
#include "Trace.h"

using namespace std;

template <typename T, bool Traced = false>
class BinomialHeap
{
private:
    struct Node
    {
        T key;
        int degree;
        Node* child;
        Node* sibling;
        Node(const T& k) : key(k), degree(0), child(nullptr), sibling(nullptr) {}
    };

    Node* head;
    int count;
    Tracer* tracer = nullptr;

public:
    BinomialHeap() : head(nullptr), count(0) {}
    ~BinomialHeap() { clear(); }

    BinomialHeap(const BinomialHeap&) = delete;
    BinomialHeap& operator=(const BinomialHeap&) = delete;

    bool empty() const { return head == nullptr; }
    int  size()  const { return count; }

    const T& findMin() const
    {
        if (!head) throw runtime_error("findMin on empty heap");
        Node* best = head;
        for (Node* r = head->sibling; r; r = r->sibling)
            if (r->key < best->key) best = r;
        return best->key;
    }

    void insert(const T& value)
    {
        Node* n = new Node(value);
        if (Traced && tracer) note("Insert " + keyText(value) + ": make a one-node tree B0 and merge it in (like adding 1 to a binary number).", {{nodeId(n), "in"}}, head, n);
        head = unionLists(head, n, "");
        count++;
        if (Traced && tracer) note("Done. Roots: " + rootOrders(head) + ".");
    }

    T extractMin()
    {
        if (!head) throw runtime_error("extractMin on empty heap");

        Node* minPrev = nullptr;
        Node* minNode = head;
        Node* prev = head;
        for (Node* r = head->sibling; r; prev = r, r = r->sibling)
        {
            if (Traced && tracer) tracer->comparisons++;
            if (r->key < minNode->key) { minNode = r; minPrev = prev; }
        }
        if (Traced && tracer)
        {
            vector<pair<long long, string>> hi;
            int roots = 0;
            for (Node* r = head; r; r = r->sibling) { hi.push_back({nodeId(r), r == minNode ? "del" : "cmp"}); roots++; }
            note("Scan the " + to_string(roots) + " root(s): the minimum is " + keyText(minNode->key) + " (root of a B" + to_string(minNode->degree) + ").", hi);
        }

        if (minPrev) minPrev->sibling = minNode->sibling;
        else         head = minNode->sibling;

        Node* childList = nullptr;
        Node* c = minNode->child;
        while (c)
        {
            Node* next = c->sibling;
            c->sibling = childList;
            childList = c;
            c = next;
        }
        if (Traced && tracer) note("Remove " + keyText(minNode->key) + ". Its " + to_string(minNode->degree) + " children (" + (childList ? rootOrders(childList) : string("none")) + ") become a second heap, shown below.", {}, head, childList);

        head = unionLists(head, childList, "Union:");

        T result = minNode->key;
        delete minNode;
        count--;
        if (Traced && tracer) note("Extracted " + keyText(result) + "." + (head ? " Roots: " + rootOrders(head) + "." : string(" Heap is empty.")));
        return result;
    }

    void merge(BinomialHeap& other)
    {
        if (Traced && tracer) note("Merge with heap B of " + to_string(other.count) + " keys (trees " + rootOrders(other.head) + ", shown below).", {}, head, other.head);
        head = unionLists(head, other.head, "Union:");
        count += other.count;
        other.head = nullptr;
        other.count = 0;
        if (Traced && tracer) note("Merge done: only O(log n) links. Roots: " + rootOrders(head) + ".");
    }

    void clear()
    {
        deleteList(head);
        head = nullptr;
        count = 0;
    }

    vector<int> treeOrders() const
    {
        vector<int> orders;
        for (Node* r = head; r; r = r->sibling) orders.push_back(r->degree);
        return orders;
    }

    void setTracer(Tracer* t) { tracer = t; }
    void traceState(const string& message) { if (Traced && tracer) note(message); }
    string rootsText() const { return head ? rootOrders(head) : string("none"); }

    string drawText() const
    {
        string out;
        for (Node* r = head; r; r = r->sibling)
        {
            out += "  B" + to_string(r->degree) + " (" + to_string(1 << r->degree) + " nodes)\n";
            drawNode(r, "    ", out);
        }
        return out.empty() ? "  (empty)\n" : out;
    }

private:

    static void link(Node* y, Node* x)
    {
        y->sibling = x->child;
        x->child = y;
        x->degree++;
    }

    static Node* mergeRootLists(Node* a, Node* b)
    {
        Node dummy(T{});
        Node* tail = &dummy;
        while (a && b)
        {
            if (a->degree <= b->degree) { tail->sibling = a; a = a->sibling; }
            else                         { tail->sibling = b; b = b->sibling; }
            tail = tail->sibling;
        }
        tail->sibling = a ? a : b;
        return dummy.sibling;
    }

    Node* unionLists(Node* a, Node* b, const char* label)
    {
        vector<pair<long long, string>> incoming;
        if (Traced && tracer) markAll(b, incoming);

        Node* h = mergeRootLists(a, b);
        if (!h) return nullptr;
        if (Traced && tracer && b) note(string(label) + (label[0] ? " " : "") + "Merge both root lists, sorted by order: " + rootOrders(h) + ".", incoming, h);

        Node* prev = nullptr;
        Node* x = h;
        Node* next = x->sibling;
        while (next)
        {
            bool differentDegree = (x->degree != next->degree);
            bool threeInARow = (next->sibling && next->sibling->degree == x->degree);
            if (differentDegree || threeInARow)
            {

                prev = x;
                x = next;
            }
            else
            {
                int d = x->degree;
                if (Traced && tracer)
                {
                    tracer->comparisons++; tracer->links++;
                    note("Two B" + to_string(d) + " trees (roots " + keyText(x->key) + " and " + keyText(next->key) + "). Link them into one B" + to_string(d + 1) + ".", {{nodeId(x), "cmp"}, {nodeId(next), "cmp"}}, h);
                }
                Node* root;
                Node* kid;
                if (!(next->key < x->key))
                {

                    x->sibling = next->sibling;
                    link(next, x);
                    root = x; kid = next;
                }
                else
                {

                    if (prev) prev->sibling = next;
                    else      h = next;
                    link(x, next);
                    root = next; kid = x;
                    x = next;
                }
                if (Traced && tracer) note(keyText(root->key) + " <= " + keyText(kid->key) + ", so " + keyText(kid->key) + "'s tree becomes the leftmost child of " + keyText(root->key) + ". Now a B" + to_string(d + 1) + ".", {{nodeId(root), "ok"}, {nodeId(kid), "ok"}}, h);
            }
            next = x->sibling;
        }
        return h;
    }

    static void deleteList(Node* n)
    {
        vector<Node*> stack;
        if (n) stack.push_back(n);
        while (!stack.empty())
        {
            Node* cur = stack.back();
            stack.pop_back();
            if (cur->child)   stack.push_back(cur->child);
            if (cur->sibling) stack.push_back(cur->sibling);
            delete cur;
        }
    }

    static long long nodeId(const Node* n) { return (long long)(reinterpret_cast<uintptr_t>(n) & 0xFFFFFFFFFFFFull); }

    static string rootOrders(Node* list)
    {
        string s;
        for (Node* r = list; r; r = r->sibling) s += (s.empty() ? "B" : ", B") + to_string(r->degree);
        return s;
    }
    static void markAll(Node* n, vector<pair<long long, string>>& out)
    {
        for (; n; n = n->sibling) { out.push_back({nodeId(n), "in"}); markAll(n->child, out); }
    }
    static string treeJson(Node* n)
    {
        string s = "{\"id\":" + to_string(nodeId(n)) + ",\"key\":" + keyText(n->key) + ",\"deg\":" + to_string(n->degree) + ",\"ch\":[";
        bool first = true;
        for (Node* c = n->child; c; c = c->sibling) { s += (first ? "" : ",") + treeJson(c); first = false; }
        return s + "]}";
    }
    static string listJson(Node* list)
    {
        string s = "[";
        for (Node* r = list; r; r = r->sibling) s += (r == list ? "" : ",") + treeJson(r);
        return s + "]";
    }
    static void drawNode(Node* n, const string& indent, string& out)
    {
        out += indent + keyText(n->key) + "\n";
        for (Node* c = n->child; c; c = c->sibling) drawNode(c, indent + "|   ", out);
    }

    void note(const string& msg, const vector<pair<long long, string>>& hi = {}, Node* list = nullptr, Node* extra = nullptr)
    {
        if (!list && !extra) list = head;
        string s = "{\"roots\":" + listJson(list) + ",\"extra\":" + (extra ? listJson(extra) : string("null")) + ",\"hi\":{";
        for (size_t k = 0; k < hi.size(); k++) s += (k ? ",\"" : "\"") + to_string(hi[k].first) + "\":\"" + hi[k].second + "\"";
        s += "},\"msg\":\"" + jsonEscape(msg) + "\"}";
        tracer->steps.push_back(s);
    }
};

#endif
