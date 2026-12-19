// Trace.h
// Team 53 - SWE 210 Data Structures and Algorithms
//
// Optional step recorder used by the graphical interface and the console.
// When a heap has a Tracer attached, every comparison, swap and link is
// counted, and each step is saved as one JSON snapshot that the web UI
// animates. When no Tracer is attached (the benchmark), the heaps skip all
// of this, so the timing is not affected.

#ifndef TRACE_H
#define TRACE_H

#include <string>
#include <vector>
#include <sstream>

struct Tracer
{
    std::vector<std::string> steps;   // one JSON object per step
    long comparisons = 0;
    long swaps = 0;                    // binary heap
    long links = 0;                    // binomial heap

    void reset() { steps.clear(); comparisons = swaps = links = 0; }
};

// Escape text so it can be placed inside a JSON string.
inline std::string jsonEscape(const std::string& s)
{
    std::string out;
    for (char c : s)
    {
        switch (c)
        {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': break;
            case '\t': out += "\\t";  break;
            default:   out += c;
        }
    }
    return out;
}

// Any key type that works with << can be shown in messages.
template <typename T>
std::string keyText(const T& value)
{
    std::ostringstream o;
    o << value;
    return o.str();
}

#endif
