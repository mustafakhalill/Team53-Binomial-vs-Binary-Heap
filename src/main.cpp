#include "WebServer.h"
#include "ConsoleUI.h"

using namespace std;

int main(int argc, char* argv[])
{
    string arg = argc > 1 ? argv[1] : "";
    if (arg == "--test")    return runTests(cout) ? 0 : 1;
    if (arg == "--bench")   { if (!runTests(cout)) return 1; runBenchmark({1000, 10000, 100000, 1000000}, 5, cout); return 0; }
    if (arg == "--gui")     { WebServer().run(); return 0; }
    if (arg == "--console") { ConsoleUI().run(); return 0; }

    while (true)
    {
        cout << "\n=============================================\n"
                  << "  Team 53: Binomial Heap vs Binary Heap\n"
                  << "=============================================\n"
                  << "  1) Graphical interface (opens in your browser)\n"
                  << "  2) Console interface\n"
                  << "  0) Exit\n"
                  << "Choice: ";
        int choice;
        if (!(cin >> choice)) break;
        if (choice == 0) break;
        if (choice == 1) WebServer().run();
        else if (choice == 2) ConsoleUI().run();
        else cout << "Please choose 1, 2 or 0.\n";
    }
    return 0;
}
