#include <iostream>
#include <ctime>

unsigned long rngState = 7UL;
int randRange(int lo, int hi) {
    rngState = rngState * 1103515245UL + 12345UL;
    unsigned long r = (rngState >> 16) & 0x7FFFUL;
    return lo + static_cast<int>(r % static_cast<unsigned long>(hi - lo + 1));
}

void printFixed3(double val) {
    if (val < 0.0) { std::cout << "-"; val = -val; }
    long scaled = static_cast<long>(val * 1000.0 + 0.5);
    long whole = scaled / 1000;
    long frac = scaled % 1000;
    std::cout << whole << ".";
    if (frac < 100) std::cout << "0";
    if (frac < 10) std::cout << "0";
    std::cout << frac;
}

// Forward-star (linked-index array) graph representation (replaces dynamic 2D container)
struct Graph {
    int V;
    int maxE;
    int edgeCount;
    int* head;
    int* to;
    int* nxt;

    Graph(int vertices, int capEdges) : V(vertices), maxE(capEdges), edgeCount(0) {
        head = new int[V];
        to = new int[capEdges];
        nxt = new int[capEdges];
        for (int i = 0; i < V; ++i) head[i] = -1;
    }
    ~Graph() {
        delete[] head;
        delete[] to;
        delete[] nxt;
    }
    void addEdge(int u, int v) {
        // Insert at head (or keep reverse order via helper if needed)
        to[edgeCount] = v;
        nxt[edgeCount] = head[u];
        head[u] = edgeCount;
        ++edgeCount;
    }
};

// Reverse array in-place (replaces library reverse helper)
void reverseArray(int* arr, int len) {
    int l = 0, r = len - 1;
    while (l < r) {
        int tmp = arr[l];
        arr[l] = arr[r];
        arr[r] = tmp;
        ++l; --r;
    }
}

struct TopoResult {
    bool isDAG;
    int* order;
    int orderLen;
    int* disc;
    int* fin;
    TopoResult(int V) : isDAG(false), orderLen(0) {
        order = new int[V];
        disc = new int[V];
        fin = new int[V];
        for (int i = 0; i < V; ++i) { order[i] = 0; disc[i] = 0; fin[i] = 0; }
    }
    ~TopoResult() {
        delete[] order;
        delete[] disc;
        delete[] fin;
    }
};

// 3-color DFS: 0 = unvisited, 1 = visiting (on recursion stack), 2 = finished
bool dfsVisit(int u, const Graph& g, int* state, TopoResult& res, int& timer) {
    state[u] = 1;
    res.disc[u] = ++timer;
    for (int e = g.head[u]; e != -1; e = g.nxt[e]) {
        int v = g.to[e];
        if (state[v] == 1) return false; // back-edge => cycle detected
        if (state[v] == 0) {
            if (!dfsVisit(v, g, state, res, timer)) return false;
        }
    }
    state[u] = 2;
    res.fin[u] = ++timer;
    res.order[res.orderLen++] = u;
    return true;
}

void topoSortDFS(const Graph& g, TopoResult& res) {
    int* state = new int[g.V];
    for (int i = 0; i < g.V; ++i) {
        state[i] = 0;
        res.disc[i] = 0;
        res.fin[i] = 0;
    }
    res.orderLen = 0;
    res.isDAG = true;
    int timer = 0;
    for (int i = 0; i < g.V; ++i) {
        if (state[i] == 0) {
            if (!dfsVisit(i, g, state, res, timer)) {
                res.isDAG = false;
                delete[] state;
                return;
            }
        }
    }
    reverseArray(res.order, res.orderLen);
    delete[] state;
}

// Kahn's BFS topological sort using manual array queue (replaces library queue container)
void topoSortKahn(const Graph& g, TopoResult& res) {
    int* indeg = new int[g.V];
    int* q = new int[g.V];
    for (int i = 0; i < g.V; ++i) indeg[i] = 0;
    for (int u = 0; u < g.V; ++u) {
        for (int e = g.head[u]; e != -1; e = g.nxt[e]) indeg[g.to[e]]++;
    }
    int qHead = 0, qTail = 0;
    for (int i = 0; i < g.V; ++i) {
        if (indeg[i] == 0) q[qTail++] = i;
    }
    res.orderLen = 0;
    while (qHead < qTail) {
        int u = q[qHead++];
        res.order[res.orderLen++] = u;
        for (int e = g.head[u]; e != -1; e = g.nxt[e]) {
            int v = g.to[e];
            if (--indeg[v] == 0) q[qTail++] = v;
        }
    }
    res.isDAG = (res.orderLen == g.V);
    delete[] indeg;
    delete[] q;
}

bool verifyOrder(const Graph& g, const TopoResult& res) {
    if (!res.isDAG || res.orderLen != g.V) return false;
    int* pos = new int[g.V];
    for (int i = 0; i < g.V; ++i) pos[i] = -1;
    for (int i = 0; i < res.orderLen; ++i) pos[res.order[i]] = i;
    bool ok = true;
    for (int u = 0; u < g.V && ok; ++u) {
        for (int e = g.head[u]; e != -1; e = g.nxt[e]) {
            if (pos[u] >= pos[g.to[e]]) { ok = false; break; }
        }
    }
    delete[] pos;
    return ok;
}

void printOrder(const TopoResult& res) {
    if (!res.isDAG) {
        std::cout << "Cycle detected! No topological ordering exists.\n";
        return;
    }
    for (int i = 0; i < res.orderLen; ++i)
        std::cout << res.order[i] << (i + 1 < res.orderLen ? " -> " : "\n");
}

int main() {
    // Note: forward-star prepends edges, so add in reverse to visit neighbors in natural order
    std::cout << "=== Test Case 1: Standard 6-Vertex DAG (Course Prerequisites) ===\n";
    Graph g1(6, 10);
    g1.addEdge(5, 0); g1.addEdge(5, 2);
    g1.addEdge(4, 1); g1.addEdge(4, 0);
    g1.addEdge(2, 3); g1.addEdge(3, 1);
    TopoResult r1(6);
    topoSortDFS(g1, r1);
    std::cout << "DFS Order:  "; printOrder(r1);
    std::cout << "Timestamps (disc/fin): ";
    for (int i = 0; i < 6; ++i) std::cout << i << ":(" << r1.disc[i] << "/" << r1.fin[i] << ") ";
    std::cout << "\nValid: " << (verifyOrder(g1, r1) ? "PASS" : "FAIL") << "\n\n";

    std::cout << "=== Test Case 2: Disconnected DAG ===\n";
    Graph g2(5, 5);
    g2.addEdge(0, 1); g2.addEdge(2, 3);
    TopoResult r2(5);
    topoSortDFS(g2, r2);
    std::cout << "DFS Order:  "; printOrder(r2);
    std::cout << "Valid: " << (verifyOrder(g2, r2) ? "PASS" : "FAIL") << "\n\n";

    std::cout << "=== Test Case 3: Single Vertex Boundary (V=1, E=0) ===\n";
    Graph g3(1, 1);
    TopoResult r3(1);
    topoSortDFS(g3, r3);
    std::cout << "DFS Order:  "; printOrder(r3);
    std::cout << "Valid: " << (verifyOrder(g3, r3) ? "PASS" : "FAIL") << "\n\n";

    std::cout << "=== Test Case 4: Cyclic Graph (Special Case) ===\n";
    Graph g4(3, 5);
    g4.addEdge(0, 1); g4.addEdge(1, 2); g4.addEdge(2, 0);
    TopoResult r4(3);
    topoSortDFS(g4, r4);
    std::cout << "DFS Result: "; printOrder(r4);
    std::cout << "Cycle Flag: " << (!r4.isDAG ? "PASS" : "FAIL") << "\n\n";

    std::cout << "=== Test Case 5: Diamond DAG ===\n";
    Graph g5(4, 6);
    g5.addEdge(0, 2); g5.addEdge(0, 1); g5.addEdge(1, 3); g5.addEdge(2, 3);
    TopoResult r5(4), rk5(4);
    topoSortDFS(g5, r5);
    topoSortKahn(g5, rk5);
    std::cout << "DFS Order:  "; printOrder(r5);
    std::cout << "Kahn Order: "; printOrder(rk5);
    std::cout << "Valid: " << (verifyOrder(g5, r5) ? "PASS" : "FAIL") << "\n\n";

    std::cout << "=== Benchmark (ms): DFS vs Kahn on random DAGs (E ~ 5V) ===\n";
    int vs[5] = {1000, 5000, 10000, 25000, 50000};
    for (int idx = 0; idx < 5; ++idx) {
        int V = vs[idx];
        Graph g(V, V * 5 + 10);
        for (int u = 0; u < V; ++u) {
            for (int k = 0; k < 5; ++k) {
                int v = u + randRange(1, 200);
                if (v < V) g.addEdge(u, v);
            }
        }
        TopoResult rd(V), rk(V);
        int reps = (V <= 1000) ? 1000 : ((V <= 5000) ? 200 : ((V <= 10000) ? 100 : ((V <= 25000) ? 40 : 20)));

        std::clock_t d0 = std::clock();
        for (int r = 0; r < reps; ++r) topoSortDFS(g, rd);
        std::clock_t d1 = std::clock();
        double dfsMs = (1000.0 * (d1 - d0) / CLOCKS_PER_SEC) / reps;

        std::clock_t k0 = std::clock();
        for (int r = 0; r < reps; ++r) topoSortKahn(g, rk);
        std::clock_t k1 = std::clock();
        double kahnMs = (1000.0 * (k1 - k0) / CLOCKS_PER_SEC) / reps;

        if (!rd.isDAG || !rk.isDAG) std::cerr << "Error!\n";
        std::cout << "V=" << V << " E=" << g.edgeCount << " dfs_ms="; printFixed3(dfsMs);
        std::cout << " kahn_ms="; printFixed3(kahnMs);
        std::cout << "\n";
    }
    return 0;
}
