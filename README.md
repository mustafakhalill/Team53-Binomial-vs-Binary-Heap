# Binomial Heap vs Binary Heap Benchmark

**Team 53 · SWE 210 Data Structures and Algorithms · Misr International University**

We built two priority queues in C++, a **binary heap** (array) and a **binomial heap** (linked binomial trees), checked them with 17 correctness tests, and measured which one is faster for each operation from 1,000 to 1,000,000 keys.

## Result

At 1,000,000 keys the binary heap is faster for insert (2.1x), extract-min (8.7x) and a mixed workload (1.7x).
The binomial heap wins **merge** by about 2,500x (2.9 µs against 7.2 ms), because it only links a few trees while the binary heap must copy and rebuild every key.

## Who would use it

- **Students** revising heaps before an exam: step through every insert, extract-min and merge and check their hand traces.
- **Teaching assistants** in a lab: show a correct binomial union on the projector instead of drawing it on the board.
- **Developers** choosing a priority queue for a job scheduler: measure both heaps at their own workload size before deciding.

## How to run

1. Open the `src` folder and double-click `heaps.exe` (Windows). If SmartScreen warns: More info, then Run anyway.
2. Choose:
   - `1` **Graphical interface**: opens in your browser. Every button runs the real C++ heaps and animates each step.
   - `2` **Console interface**: the same operations in the terminal.

Keep `Heap_Visualizer.html` in the same folder as the program.

### Build it yourself

| System | Command |
|---|---|
| Windows (MinGW) | `g++ -O2 -std=c++17 main.cpp -o heaps.exe -lws2_32` |
| Linux / macOS | `g++ -O2 -std=c++17 main.cpp -o heaps` |
| Code::Blocks | compiler flag `-std=c++17`, linker library `ws2_32` |
| Visual Studio | add all files, C++17, Release |

Other options: `heaps --test` (tests), `heaps --bench` (benchmark, writes `results.csv` and `results.json`), `heaps --gui`, `heaps --console`.

## Project structure

| Path | What it is | Member |
|---|---|---|
| `src/main.cpp` | Start menu (1 = graphical, 2 = console) | Khalil |
| `src/WebServer.h` | Local web server for the graphical interface | Khalil |
| `src/Trace.h` | Step recorder for the interfaces | Khalil |
| `src/Heap_Visualizer.html` | The graphical interface page | Khalil |
| `src/BinaryHeap.h` | Binary heap (array) | Ali |
| `src/ConsoleUI.h` | Console interface | Ali |
| `src/BinomialHeap.h` | Binomial heap (linked trees) | Mohamed Hany |
| `src/Tests.h` | 17 correctness tests | Mohannad |
| `src/Benchmark.h` | Timing benchmark | Seif |
| `results/` | Benchmark results (CSV and JSON) | Seif |
| `docs/` | Report, presentation, study guide | All |

## Team

| ID | Name | Part |
|---|---|---|
| 2023/06175 | Mustafa Ahmed Naeem Khalil Ibrahim | Planning, graphical interface, connecting it to the C++ code |
| 2024/06582 | Ali Mohamed Ismail Bahnasi Shams | Binary heap, console interface |
| 2025/04499 | Mohamed Hany Kamel Abdelfattah | Binomial heap structure, report |
| 2024/00774 | Mohannad Tamer Abd El Samea Mohamed Abdelaal | Binomial heap operations, tests, presentation |
| 2024/02993 | Seif Tamer Mohamed Fahmy Hamed | Benchmark, results |
