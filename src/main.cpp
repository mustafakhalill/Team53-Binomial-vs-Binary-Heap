// main.cpp
// Team 53 - Binomial Heap vs Binary Heap Benchmark
// SWE 210 Data Structures and Algorithms, MIU
//
// Build (Linux / macOS):  g++ -O2 -std=c++17 main.cpp -o heaps
// Build (Windows, MinGW): g++ -O2 -std=c++17 main.cpp -o heaps.exe -lws2_32
// Visual Studio: add all files to a project, C++17, Release. Nothing else needed.
//
// Run:  ./heaps            start menu: 1 = graphical interface, 2 = console
//       ./heaps --gui      straight to the graphical interface
//       ./heaps --console  straight to the console interface
//       ./heaps --test     correctness tests only
//       ./heaps --bench    tests, then the full benchmark (writes results.csv / results.json)
//
// Files:
//   BinaryHeap.h    the binary heap (array)
//   BinomialHeap.h  the binomial heap (linked trees)
//   Trace.h         step recorder used by the interfaces
//   Tests.h         the 17 correctness tests
//   Benchmark.h     the timing benchmark
//   ConsoleUI.h     option 2: console interface
//   WebServer.h     option 1: graphical interface (serves Heap_Visualizer.html)

#include "WebServer.h"     // first, so Windows headers are set up correctly
#include "ConsoleUI.h"

int main(int argc, char* argv[])
{
    std::string arg = argc > 1 ? argv[1] : "";
    if (arg == "--test")    return runTests(std::cout) ? 0 : 1;
    if (arg == "--bench")   { if (!runTests(std::cout)) return 1; runBenchmark({1000, 10000, 100000, 1000000}, 5, std::cout); return 0; }
    if (arg == "--gui")     { WebServer().run(); return 0; }
    if (arg == "--console") { ConsoleUI().run(); return 0; }

    while (true)
    {
        std::cout << "\n=============================================\n"
                  << "  Team 53: Binomial Heap vs Binary Heap\n"
                  << "=============================================\n"
                  << "  1) Graphical interface (opens in your browser)\n"
                  << "  2) Console interface\n"
                  << "  0) Exit\n"
                  << "Choice: ";
        int choice;
        if (!(std::cin >> choice)) break;
        if (choice == 0) break;
        if (choice == 1) WebServer().run();
        else if (choice == 2) ConsoleUI().run();
        else std::cout << "Please choose 1, 2 or 0.\n";
    }
    return 0;
}
