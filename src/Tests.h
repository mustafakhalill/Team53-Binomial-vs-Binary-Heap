#ifndef TESTS_H
#define TESTS_H

#include "Benchmark.h"

using namespace std;

inline bool runTests(ostream& out)
{
    bool ok = true;
    auto check = [&](bool cond, const string& name)
    {
        out << (cond ? "  [PASS] " : "  [FAIL] ") << name << "\n";
        if (!cond) ok = false;
    };

    out << "\nCorrectness tests\n";

    for (int n : {0, 1, 2, 13, 100, 5000})
    {
        vector<int> keys = randomKeys(n, 7 + n);
        vector<int> sorted = keys;
        sort(sorted.begin(), sorted.end());

        BinaryHeap<int> bh;
        BinomialHeap<int> bn;
        for (int k : keys) { bh.insert(k); bn.insert(k); }

        vector<int> outBh, outBn;
        while (!bh.empty()) outBh.push_back(bh.extractMin());
        while (!bn.empty()) outBn.push_back(bn.extractMin());

        check(outBh == sorted, "Binary heap sorts " + to_string(n) + " keys");
        check(outBn == sorted, "Binomial heap sorts " + to_string(n) + " keys");
    }

    {
        vector<int> keys = {5, -3, 5, 0, -3, 9, 5, 1};
        vector<int> sorted = keys; sort(sorted.begin(), sorted.end());
        BinaryHeap<int> bh; BinomialHeap<int> bn;
        for (int k : keys) { bh.insert(k); bn.insert(k); }
        vector<int> a, b;
        while (!bh.empty()) a.push_back(bh.extractMin());
        while (!bn.empty()) b.push_back(bn.extractMin());
        check(a == sorted && b == sorted, "Duplicates and negative keys");
    }

    {
        BinomialHeap<int> bn;
        for (int i = 0; i < 13; i++) bn.insert(i);
        check(bn.treeOrders() == vector<int>({0, 2, 3}), "13 keys give trees of order 0, 2, 3 (13 = 1101b)");
    }

    {
        vector<int> a = randomKeys(3000, 11), b = randomKeys(2000, 12);
        vector<int> all = a; all.insert(all.end(), b.begin(), b.end());
        sort(all.begin(), all.end());

        BinaryHeap<int> h1(a), h2(b);
        h1.merge(h2);
        BinomialHeap<int> g1, g2;
        for (int k : a) g1.insert(k);
        for (int k : b) g2.insert(k);
        g1.merge(g2);

        vector<int> o1, o2;
        while (!h1.empty()) o1.push_back(h1.extractMin());
        while (!g1.empty()) o2.push_back(g1.extractMin());
        check(o1 == all && h2.empty(), "Binary heap merge");
        check(o2 == all && g2.empty(), "Binomial heap merge");
    }

    {
        mt19937 rng(99);
        BinaryHeap<int> bh; BinomialHeap<int> bn; vector<int> ref;
        bool same = true;
        for (int step = 0; step < 20000; step++)
        {
            if (ref.empty() || rng() % 3 != 0)
            {
                int k = (int)(rng() % 1000);
                bh.insert(k); bn.insert(k); ref.push_back(k); push_heap(ref.begin(), ref.end(), greater<int>());
            }
            else
            {
                pop_heap(ref.begin(), ref.end(), greater<int>());
                int expect = ref.back(); ref.pop_back();
                if (bh.extractMin() != expect || bn.extractMin() != expect) same = false;
            }
            if (!ref.empty() && (bh.findMin() != ref.front() || bn.findMin() != ref.front())) same = false;
        }
        check(same, "20,000 mixed insert / extractMin / findMin steps");
    }

    out << (ok ? "All tests passed.\n" : "SOME TESTS FAILED.\n");
    return ok;
}

#endif
