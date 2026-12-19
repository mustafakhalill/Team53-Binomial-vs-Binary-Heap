#ifndef TRACE_H
#define TRACE_H

#include <string>
#include <vector>
#include <sstream>

using namespace std;

struct Tracer
{
    vector<string> steps;
    long comparisons = 0;
    long swaps = 0;
    long links = 0;

    void reset() { steps.clear(); comparisons = swaps = links = 0; }
};

inline string jsonEscape(const string& s)
{
    string out;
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

template <typename T>
string keyText(const T& value)
{
    ostringstream o;
    o << value;
    return o.str();
}

#endif
