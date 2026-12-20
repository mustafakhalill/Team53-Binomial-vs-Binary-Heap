#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <chrono>
#include <functional>
#include "BinaryHeap.h"
#include "BinomialHeap.h"

using namespace std;
using Clock = chrono::steady_clock;

inline vector<int> randomKeys(int n, unsigned seed)
{
    mt19937 rng(seed);
    uniform_int_distribution<int> dist(0, 1000000000);
    vector<int> v(n);
    for (int& x : v) x = dist(rng);
    return v;
}

inline double timeOnce(const function<void()>& setup, const function<void()>& work)
{
    setup();
    auto start = Clock::now();
    work();
    auto stop = Clock::now();
    return chrono::duration<double, milli>(stop - start).count();
}

inline double median(vector<double> v)
{
    sort(v.begin(), v.end());
    return v[v.size() / 2];
}

inline volatile long long sink = 0;

struct Result
{
    string operation;
    int n;
    double binaryMs;
    double binomialMs;
};

inline string resultsJson(const vector<Result>& results)
{
    ostringstream js;
    js << "[\n";
    for (size_t i = 0; i < results.size(); i++)
    {
        auto& r = results[i];
        js << "  {\"operation\": \"" << r.operation << "\", \"n\": " << r.n
           << ", \"binary_ms\": " << r.binaryMs << ", \"binomial_ms\": " << r.binomialMs << "}"
           << (i + 1 < results.size() ? ",\n" : "\n");
    }
    js << "]\n";
    return js.str();
}

inline vector<Result> runBenchmark(const vector<int>& sizes, int reps, ostream& out)
{
    vector<Result> results;

    out << "\nBenchmark (median of " << reps << " runs, times in ms)\n";
    out << left << setw(22) << "Operation" << setw(10) << "n"
         << right << setw(14) << "Binary" << setw(14) << "Binomial" << setw(12) << "Faster" << "\n";
    out << string(72, '-') << "\n";

    auto record = [&](const string& op, int n, double a, double b)
    {
        results.push_back({op, n, a, b});
        out << left << setw(22) << op << setw(10) << n << right << fixed << setprecision(3)
             << setw(14) << a << setw(14) << b
             << setw(12) << (a <= b ? "Binary" : "Binomial") << "\n";
    };

    for (int n : sizes)
    {
        vector<int> keys = randomKeys(n, 2026);
        vector<int> keys2 = randomKeys(n, 2027);

        {
            vector<double> tA, tB;
            for (int r = 0; r < reps; r++)
            {
                BinaryHeap<int> bh;
                tA.push_back(timeOnce([&] { bh.clear(); }, [&] { for (int k : keys) bh.insert(k); }));
                BinomialHeap<int> bn;
                tB.push_back(timeOnce([&] { bn.clear(); }, [&] { for (int k : keys) bn.insert(k); }));
            }
            record("Insert n", n, median(tA), median(tB));
        }

        {
            BinaryHeap<int> bh; BinomialHeap<int> bn;
            for (int k : keys) { bh.insert(k); bn.insert(k); }
            vector<double> tA, tB;
            for (int r = 0; r < reps; r++)
            {
                tA.push_back(timeOnce([] {}, [&] { long long s = 0; for (int i = 0; i < n; i++) s += bh.findMin(); sink += s; }));
                tB.push_back(timeOnce([] {}, [&] { long long s = 0; for (int i = 0; i < n; i++) s += bn.findMin(); sink += s; }));
            }
            record("FindMin x n", n, median(tA), median(tB));
        }

        {
            vector<double> tA, tB;
            for (int r = 0; r < reps; r++)
            {
                BinaryHeap<int> bh;
                tA.push_back(timeOnce([&] { bh.clear(); for (int k : keys) bh.insert(k); },
                                      [&] { long long s = 0; while (!bh.empty()) s += bh.extractMin(); sink += s; }));
                BinomialHeap<int> bn;
                tB.push_back(timeOnce([&] { bn.clear(); for (int k : keys) bn.insert(k); },
                                      [&] { long long s = 0; while (!bn.empty()) s += bn.extractMin(); sink += s; }));
            }
            record("ExtractMin x n", n, median(tA), median(tB));
        }

        {
            vector<double> tA, tB;
            for (int r = 0; r < reps; r++)
            {
                BinaryHeap<int> a1, a2;
                tA.push_back(timeOnce([&] { a1 = BinaryHeap<int>(keys); a2 = BinaryHeap<int>(keys2); },
                                      [&] { a1.merge(a2); }));
                BinomialHeap<int> b1, b2;
                tB.push_back(timeOnce([&] { b1.clear(); b2.clear(); for (int k : keys) b1.insert(k); for (int k : keys2) b2.insert(k); },
                                      [&] { b1.merge(b2); }));
            }
            record("Merge two heaps", n, median(tA), median(tB));
        }

        {
            mt19937 opRng(5);
            vector<char> ops(n);
            for (char& o : ops) o = (opRng() % 3 == 0) ? 'E' : 'I';
            vector<double> tA, tB;
            for (int r = 0; r < reps; r++)
            {
                BinaryHeap<int> bh;
                tA.push_back(timeOnce([&] { bh.clear(); }, [&] {
                    long long s = 0;
                    for (int i = 0; i < n; i++)
                        if (ops[i] == 'I' || bh.empty()) bh.insert(keys[i]); else s += bh.extractMin();
                    sink += s; }));
                BinomialHeap<int> bn;
                tB.push_back(timeOnce([&] { bn.clear(); }, [&] {
                    long long s = 0;
                    for (int i = 0; i < n; i++)
                        if (ops[i] == 'I' || bn.empty()) bn.insert(keys[i]); else s += bn.extractMin();
                    sink += s; }));
            }
            record("Mixed workload", n, median(tA), median(tB));
        }
    }

    ofstream csv("results.csv");
    csv << "operation,n,binary_ms,binomial_ms\n";
    for (auto& r : results) csv << r.operation << "," << r.n << "," << r.binaryMs << "," << r.binomialMs << "\n";

    ofstream js("results.json");
    js << resultsJson(results);

    out << "\nSaved results.csv and results.json.\n";
    return results;
}

#endif
