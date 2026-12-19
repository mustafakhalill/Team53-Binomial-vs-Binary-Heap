#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include <iostream>
#include <string>
#include <vector>
#include <random>
#include <limits>
#include <cstdlib>
#include "Tests.h"

using namespace std;

class ConsoleUI
{
public:
    void run()
    {
        while (true)
        {
            showHeaps();
            cout << "\n--- Console interface ---\n"
                      << " 1) Insert a key              2) Insert random keys\n"
                      << " 3) Extract-Min               4) Find-Min\n"
                      << " 5) Merge with a new heap     6) Show binomial trees\n"
                      << " 7) Load demo (13 keys)       8) Clear both heaps\n"
                      << " 9) Run correctness tests    10) Quick benchmark (1K-100K)\n"
                      << "11) Full benchmark (1K-1M)    0) Back to start menu\n"
                      << "Choice: ";
            int c = readInt();
            if (c == 0) return;
            switch (c)
            {
                case 1: { cout << "Key: "; int k = readInt(); insertKeys({k}); break; }
                case 2: { cout << "How many: "; int m = readInt(); insertKeys(randomList(m)); break; }
                case 3: extract(); break;
                case 4: findMin(); break;
                case 5: { cout << "Size of the new heap B: "; int m = readInt(); merge(randomList(m)); break; }
                case 6: cout << "\nBinomial heap trees:\n" << bn.drawText(); pause(); break;
                case 7: bh.clear(); bn.clear(); insertKeys({41, 7, 23, 15, 3, 30, 12, 9, 50, 1, 18, 27, 5}); break;
                case 8: bh.clear(); bn.clear(); cout << "Both heaps cleared.\n"; break;
                case 9: runTests(cout); pause(); break;
                case 10: runBenchmark({1000, 10000, 100000}, 3, cout); pause(); break;
                case 11: runBenchmark({1000, 10000, 100000, 1000000}, 5, cout); pause(); break;
                default: cout << "Unknown choice.\n";
            }
        }
    }

private:
    BinaryHeap<int, true> bh;
    BinomialHeap<int, true> bn;
    mt19937 rng{random_device{}()};

    static int readInt()
    {
        int x;
        while (!(cin >> x))
        {
            if (cin.eof()) exit(0);
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter a number: ";
        }
        return x;
    }
    static void pause()
    {
        cout << "\nPress Enter to continue...";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cin.get();
    }
    vector<int> randomList(int m)
    {
        if (m < 0) m = 0;
        if (m > 1000000) m = 1000000;
        uniform_int_distribution<int> d(1, 99);
        vector<int> v(m);
        for (int& x : v) x = d(rng);
        return v;
    }
    static string binaryForm(int n)
    {
        if (n == 0) return "0";
        string s;
        while (n) { s = char('0' + (n & 1)) + s; n >>= 1; }
        return s;
    }

    void showHeaps()
    {
        cout << "\n=============================================================\n";
        const auto& a = bh.items();
        cout << "Binary heap   (" << a.size() << " keys): ";
        if (a.size() <= 25) { cout << "["; for (size_t i = 0; i < a.size(); i++) cout << (i ? ", " : "") << a[i]; cout << "]"; }
        else cout << "[" << a[0] << ", " << a[1] << ", " << a[2] << ", ... ]";
        cout << "\nBinomial heap (" << bn.size() << " keys): n = " << bn.size() << " = " << binaryForm(bn.size())
                  << " in binary, trees " << bn.rootsText() << "\n";
        if (!bh.empty()) cout << "Min of both: " << bh.findMin() << " / " << bn.findMin() << "\n";
    }

    static void report(const Tracer& tb, const Tracer& tn)
    {
        cout << "  Work done -> binary heap: " << tb.comparisons << " comparisons, " << tb.swaps << " swaps"
                  << "  |  binomial heap: " << tn.comparisons << " comparisons, " << tn.links << " links\n";
    }

    void insertKeys(const vector<int>& keys)
    {
        Tracer tb, tn;
        bool count = keys.size() <= 1000;
        if (count) { bh.setTracer(&tb); bn.setTracer(&tn); }
        for (int k : keys) { bh.insert(k); bn.insert(k); }
        bh.setTracer(nullptr); bn.setTracer(nullptr);
        cout << "Inserted " << keys.size() << " key(s) into both heaps.\n";
        if (count) report(tb, tn);
    }
    void extract()
    {
        if (bh.empty()) { cout << "Both heaps are empty.\n"; return; }
        Tracer tb, tn;
        bh.setTracer(&tb); bn.setTracer(&tn);
        int a = bh.extractMin(), b = bn.extractMin();
        bh.setTracer(nullptr); bn.setTracer(nullptr);
        cout << "Extract-Min -> binary heap: " << a << ", binomial heap: " << b << (a == b ? "  (same, correct)" : "  (DIFFERENT!)") << "\n";
        report(tb, tn);
    }
    void findMin()
    {
        if (bh.empty()) { cout << "Both heaps are empty.\n"; return; }
        cout << "Find-Min -> binary heap: " << bh.findMin() << " (read index 0, O(1)), binomial heap: "
                  << bn.findMin() << " (scan the roots, O(log n))\n";
    }
    void merge(const vector<int>& keys)
    {
        BinaryHeap<int, true> b2(keys);
        BinomialHeap<int, true> n2;
        for (int k : keys) n2.insert(k);
        Tracer tb, tn;
        bool count = keys.size() <= 1000 && bh.size() <= 1000;
        if (count) { bh.setTracer(&tb); bn.setTracer(&tn); }
        bh.merge(b2); bn.merge(n2);
        bh.setTracer(nullptr); bn.setTracer(nullptr);
        cout << "Merged a new heap of " << keys.size() << " keys into both heaps.\n";
        if (count) report(tb, tn);
    }
};

#endif
