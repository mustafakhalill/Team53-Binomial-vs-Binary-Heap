#ifndef BINARY_HEAP_H
#define BINARY_HEAP_H

#include <vector>
#include <stdexcept>
#include <utility>
#include <string>
#include "Trace.h"

using namespace std;

template <typename T, bool Traced = false>
class BinaryHeap
{
public:
    BinaryHeap() {}

    explicit BinaryHeap(const vector<T>& items) : data(items)
    {
        buildHeap();
    }

    bool empty() const { return data.empty(); }
    int  size()  const { return (int)data.size(); }

    const T& findMin() const
    {
        if (data.empty()) throw runtime_error("findMin on empty heap");
        return data[0];
    }

    void insert(const T& value)
    {
        data.push_back(value);
        int last = (int)data.size() - 1;
        if (Traced && tracer) note("Insert " + keyText(value) + ": add it at the end of the array (index " + to_string(last) + ").", {{last, "in"}});
        siftUp(last);
        if (Traced && tracer) note("Done. Min is " + keyText(data[0]) + ".");
    }

    T extractMin()
    {
        if (data.empty()) throw runtime_error("extractMin on empty heap");
        T minValue = data[0];
        if (Traced && tracer) note("The minimum " + keyText(minValue) + " is the root (index 0). Remove it.", {{0, "del"}});
        data[0] = data.back();
        data.pop_back();
        if (!data.empty())
        {
            if (Traced && tracer) note("Move the last item " + keyText(data[0]) + " to the root.", {{0, "ok"}});
            siftDown(0);
        }
        if (Traced && tracer) note("Extracted " + keyText(minValue) + "." + (data.empty() ? string(" Heap is empty.") : " New min is " + keyText(data[0]) + "."));
        return minValue;
    }

    void merge(BinaryHeap& other)
    {
        if (Traced && tracer) note("Merge with heap B of " + to_string(other.size()) + " keys. A binary heap cannot link trees, so it copies B into the array...");
        int start = (int)data.size();
        data.insert(data.end(), other.data.begin(), other.data.end());
        other.data.clear();
        if (Traced && tracer)
        {
            vector<pair<int, string>> hi;
            for (int i = start; i < (int)data.size(); i++) hi.push_back({i, "in"});
            note("Copied " + to_string((int)data.size() - start) + " keys to the end. Now rebuild the whole heap (heapify): sift down every parent, last to first.", hi);
        }
        buildHeap();
        if (Traced && tracer && !data.empty()) note("Merge done: O(n + m) work. Min is " + keyText(data[0]) + ".");
    }

    void clear() { data.clear(); }

    void setTracer(Tracer* t) { tracer = t; }
    const vector<T>& items() const { return data; }
    void traceState(const string& message) { if (Traced && tracer) note(message); }

private:
    vector<T> data;
    Tracer* tracer = nullptr;

    void siftUp(int i)
    {
        while (i > 0)
        {
            int parent = (i - 1) / 2;
            if (Traced && tracer) tracer->comparisons++;
            if (data[i] < data[parent])
            {
                if (Traced && tracer) note("Compare " + keyText(data[i]) + " with its parent " + keyText(data[parent]) + ": smaller, so swap.", {{i, "cmp"}, {parent, "cmp"}});
                swap(data[i], data[parent]);
                if (Traced && tracer) { tracer->swaps++; note("Swapped. " + keyText(data[parent]) + " moved up to index " + to_string(parent) + ".", {{parent, "ok"}}); }
                i = parent;
            }
            else
            {
                if (Traced && tracer) note("Compare " + keyText(data[i]) + " with its parent " + keyText(data[parent]) + ": not smaller, stop.", {{i, "cmp"}, {parent, "cmp"}});
                break;
            }
        }
    }

    void siftDown(int i)
    {
        int n = (int)data.size();
        while (true)
        {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;
            if (left < n)  { if (Traced && tracer) tracer->comparisons++; if (data[left] < data[smallest])  smallest = left; }
            if (right < n) { if (Traced && tracer) tracer->comparisons++; if (data[right] < data[smallest]) smallest = right; }
            if (smallest == i)
            {
                if (Traced && tracer && left < n) note(keyText(data[i]) + " is not larger than its children, stop.", hiFamily(i, left, right, n));
                break;
            }
            if (Traced && tracer) note("Smallest of " + keyText(data[i]) + " and its children is " + keyText(data[smallest]) + ": swap them.", hiFamily(i, left, right, n));
            swap(data[i], data[smallest]);
            if (Traced && tracer) { tracer->swaps++; note("Swapped. " + keyText(data[smallest]) + " moved down to index " + to_string(smallest) + ".", {{smallest, "ok"}}); }
            i = smallest;
        }
    }

    void buildHeap()
    {
        for (int i = (int)data.size() / 2 - 1; i >= 0; i--)
            siftDown(i);
    }

    static vector<pair<int, string>> hiFamily(int i, int l, int r, int n)
    {
        vector<pair<int, string>> hi = {{i, "cmp"}};
        if (l < n) hi.push_back({l, "cmp"});
        if (r < n) hi.push_back({r, "cmp"});
        return hi;
    }

    void note(const string& msg, const vector<pair<int, string>>& hi = {})
    {
        string s = "{\"arr\":[";
        for (size_t k = 0; k < data.size(); k++) s += (k ? "," : "") + keyText(data[k]);
        s += "],\"hi\":{";
        for (size_t k = 0; k < hi.size(); k++) s += (k ? ",\"" : "\"") + to_string(hi[k].first) + "\":\"" + hi[k].second + "\"";
        s += "},\"msg\":\"" + jsonEscape(msg) + "\"}";
        tracer->steps.push_back(s);
    }
};

#endif
