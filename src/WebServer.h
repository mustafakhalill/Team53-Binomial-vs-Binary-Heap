// WebServer.h
// Team 53 - SWE 210 Data Structures and Algorithms
//
// Option 1 of the start menu: the graphical interface.
// A tiny web server that runs on your own computer (http://localhost:8080).
// It sends Heap_Visualizer.html to the browser, and every button in the page
// calls the real C++ heaps through a small API:
//
//   /api/ping                      is the C++ engine running?
//   /api/op?type=insert&key=8      insert into both heaps (also extract,
//                                  merge&keys=1,2,3, insertMany&keys=..., clear, demo)
//   /api/tests                     run the correctness tests
//   /api/bench?sizes=1000,10000    run the benchmark
//   /api/quit                      stop the server, back to the start menu
//
// Works on Windows (Winsock), macOS and Linux with no extra libraries.
// Windows + MinGW / Code::Blocks: add -lws2_32 to the linker options.

#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#ifdef _WIN32
  #ifndef NOMINMAX
  #define NOMINMAX
  #endif
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  typedef SOCKET socket_t;
  #define CLOSE_SOCKET closesocket
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <signal.h>
  typedef int socket_t;
  #define INVALID_SOCKET (-1)
  #define CLOSE_SOCKET close
#endif

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cstdlib>
#include "Tests.h"

class WebServer
{
public:
    void run()
    {
        std::string page = loadPage();
        if (page.empty())
        {
            std::cout << "\nCould not find Heap_Visualizer.html.\n"
                      << "Put it in the same folder as this program (or run the program from that folder).\n";
            return;
        }

#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { std::cout << "Winsock failed to start.\n"; return; }
#else
        signal(SIGPIPE, SIG_IGN);   // browser closed a connection early: ignore
#endif
        socket_t server = INVALID_SOCKET;
        int port = 0;
        for (int p = 8080; p <= 8090 && server == INVALID_SOCKET; p++)
        {
            socket_t s = ::socket(AF_INET, SOCK_STREAM, 0);
            if (s == INVALID_SOCKET) continue;
            int yes = 1;
            setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_port = htons((unsigned short)p);
            addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // only this computer can connect
            if (::bind(s, (sockaddr*)&addr, sizeof(addr)) == 0 && ::listen(s, 16) == 0) { server = s; port = p; }
            else CLOSE_SOCKET(s);
        }
        if (server == INVALID_SOCKET) { std::cout << "No free port between 8080 and 8090.\n"; cleanup(); return; }

        std::string url = "http://localhost:" + std::to_string(port);
        std::cout << "\nGraphical interface running at " << url << "\n"
                  << "Your browser should open by itself. If not, open that address.\n"
                  << "Press 'Stop C++ server' in the page (or Ctrl+C here) to finish.\n";
        openBrowser(url);

        running = true;
        while (running)
        {
            socket_t client = ::accept(server, nullptr, nullptr);
            if (client == INVALID_SOCKET) continue;
            handle(client, page);
            CLOSE_SOCKET(client);
        }
        CLOSE_SOCKET(server);
        cleanup();
        bh.setTracer(nullptr); bn.setTracer(nullptr);
        std::cout << "Server stopped.\n";
    }

private:
    BinaryHeap<int, true> bh;      // the two heaps the page works on
    BinomialHeap<int, true> bn;
    Tracer tb, tn;
    bool running = false;

    static void cleanup()
    {
#ifdef _WIN32
        WSACleanup();
#endif
    }

    static std::string loadPage()
    {
        const char* places[] = {"Heap_Visualizer.html", "ui/Heap_Visualizer.html", "../ui/Heap_Visualizer.html", "../Heap_Visualizer.html"};
        for (const char* p : places)
        {
            std::ifstream f(p, std::ios::binary);
            if (f) { std::ostringstream ss; ss << f.rdbuf(); return ss.str(); }
        }
        return "";
    }

    static void openBrowser(const std::string& url)
    {
#if defined(_WIN32)
        std::string cmd = "start \"\" \"" + url + "\"";
#elif defined(__APPLE__)
        std::string cmd = "open \"" + url + "\"";
#else
        std::string cmd = "xdg-open \"" + url + "\" >/dev/null 2>&1 &";
#endif
        if (std::system(cmd.c_str()) != 0) { /* the user can open the address by hand */ }
    }

    // ---------------- HTTP ----------------
    static void sendAll(socket_t c, const std::string& data)
    {
        size_t sent = 0;
        while (sent < data.size())
        {
            int n = ::send(c, data.data() + sent, (int)(data.size() - sent), 0);
            if (n <= 0) return;
            sent += n;
        }
    }
    static void reply(socket_t c, const std::string& type, const std::string& body, int status = 200)
    {
        std::string head = "HTTP/1.1 " + std::to_string(status) + (status == 200 ? " OK" : " Not Found") + "\r\n"
                           "Content-Type: " + type + "\r\n"
                           "Content-Length: " + std::to_string(body.size()) + "\r\n"
                           "Cache-Control: no-store\r\nConnection: close\r\n\r\n";
        sendAll(c, head + body);
    }
    static std::string urlDecode(const std::string& s)
    {
        std::string out;
        for (size_t i = 0; i < s.size(); i++)
        {
            if (s[i] == '%' && i + 2 < s.size()) { out += (char)std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
            else if (s[i] == '+') out += ' ';
            else out += s[i];
        }
        return out;
    }
    static std::map<std::string, std::string> parseQuery(const std::string& q)
    {
        std::map<std::string, std::string> m;
        std::stringstream ss(q);
        std::string part;
        while (std::getline(ss, part, '&'))
        {
            size_t eq = part.find('=');
            if (eq == std::string::npos) m[urlDecode(part)] = "";
            else m[urlDecode(part.substr(0, eq))] = urlDecode(part.substr(eq + 1));
        }
        return m;
    }
    static std::vector<int> parseInts(const std::string& s)
    {
        std::vector<int> v;
        std::stringstream ss(s);
        std::string tok;
        while (std::getline(ss, tok, ','))
            if (!tok.empty()) v.push_back(std::atoi(tok.c_str()));
        return v;
    }

    void handle(socket_t c, const std::string& page)
    {
        std::string req;
        char buf[4096];
        while (req.find("\r\n\r\n") == std::string::npos && req.size() < 65536)
        {
            int n = ::recv(c, buf, sizeof(buf), 0);
            if (n <= 0) break;
            req.append(buf, n);
        }
        // first line: GET /path?query HTTP/1.1
        std::istringstream first(req.substr(0, req.find("\r\n")));
        std::string method, target;
        first >> method >> target;
        std::string path = target, query;
        size_t qm = target.find('?');
        if (qm != std::string::npos) { path = target.substr(0, qm); query = target.substr(qm + 1); }
        auto q = parseQuery(query);

        if (path == "/" || path == "/index.html")
        {
            std::string fresh = loadPage();          // re-read, so edits to the page show up
            return reply(c, "text/html; charset=utf-8", fresh.empty() ? page : fresh);
        }
        if (path == "/api/ping") return reply(c, "application/json", "{\"engine\":\"C++\",\"ok\":true}");
        if (path == "/api/op") return reply(c, "application/json", operation(q));
        if (path == "/api/tests")
        {
            std::ostringstream out;
            bool ok = runTests(out);
            return reply(c, "application/json", std::string("{\"passed\":") + (ok ? "true" : "false") + ",\"output\":\"" + jsonEscape(out.str()) + "\"}");
        }
        if (path == "/api/bench")
        {
            std::vector<int> sizes = parseInts(q["sizes"]);
            if (sizes.empty()) sizes = {1000, 10000, 100000};
            int reps = q.count("reps") ? std::atoi(q["reps"].c_str()) : 5;
            if (reps < 1) reps = 1;
            if (reps > 9) reps = 9;
            std::cout << "Running the benchmark for the page...\n";
            std::ostringstream out;
            auto results = runBenchmark(sizes, reps, out);
            std::cout << out.str();
            return reply(c, "application/json", resultsJson(results));
        }
        if (path == "/api/quit") { running = false; return reply(c, "application/json", "{\"ok\":true}"); }
        reply(c, "text/plain", "Not found", 404);
    }

    // Runs one operation on BOTH heaps with tracing on, and returns every
    // recorded step so the page can animate exactly what the C++ code did.
    std::string operation(std::map<std::string, std::string>& q)
    {
        tb.reset(); tn.reset();
        bh.setTracer(&tb); bn.setTracer(&tn);
        const std::string type = q["type"];

        if (type == "insert")
        {
            int k = std::atoi(q["key"].c_str());
            bh.insert(k); bn.insert(k);
        }
        else if (type == "extract")
        {
            if (bh.empty()) { bh.traceState("Heap is empty."); bn.traceState("Heap is empty."); }
            else { bh.extractMin(); bn.extractMin(); }
        }
        else if (type == "merge")
        {
            std::vector<int> keys = parseInts(q["keys"]);
            BinaryHeap<int, true> b2(keys);          // heap B, built without tracing
            BinomialHeap<int, true> n2;
            for (int k : keys) n2.insert(k);
            bh.merge(b2); bn.merge(n2);
        }
        else if (type == "insertMany" || type == "demo" || type == "clear")
        {
            if (type != "insertMany") { bh.clear(); bn.clear(); }
            std::vector<int> keys = type == "demo" ? std::vector<int>{41, 7, 23, 15, 3, 30, 12, 9, 50, 1, 18, 27, 5} : parseInts(q["keys"]);
            bh.setTracer(nullptr); bn.setTracer(nullptr);       // no animation, only the result
            for (int k : keys) { bh.insert(k); bn.insert(k); }
            bh.setTracer(&tb); bn.setTracer(&tn);
            if (keys.empty()) { bh.traceState("Empty heap."); bn.traceState("Empty heap."); }
            else
            {
                std::string list;
                for (size_t i = 0; i < keys.size(); i++) list += (i ? ", " : "") + std::to_string(keys[i]);
                bh.traceState("Inserted " + std::to_string(keys.size()) + " keys: " + list + ". Min is " + std::to_string(bh.findMin()) + ".");
                bn.traceState("Inserted " + std::to_string(keys.size()) + " keys: " + list + ". Roots: " + bn.rootsText() + ".");
            }
        }
        bh.setTracer(nullptr); bn.setTracer(nullptr);

        auto join = [](const std::vector<std::string>& v)
        {
            std::string s = "[";
            for (size_t i = 0; i < v.size(); i++) s += (i ? "," : "") + v[i];
            return s + "]";
        };
        return "{\"size\":" + std::to_string(bh.size()) +
               ",\"binary\":{\"steps\":" + join(tb.steps) + ",\"cmp\":" + std::to_string(tb.comparisons) + ",\"swap\":" + std::to_string(tb.swaps) + "}" +
               ",\"binomial\":{\"steps\":" + join(tn.steps) + ",\"cmp\":" + std::to_string(tn.comparisons) + ",\"link\":" + std::to_string(tn.links) + "}}";
    }
};

#endif
