#include <iostream>
#include <ctime>

const int INF = 1000000000;
const int MAXN = 12;

unsigned long rngState = 55UL;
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

struct Node {
    int reduced[MAXN][MAXN];
    int path[MAXN + 1];
    int pathLen;
    int cost;   // lower bound
    int vertex; // current city
    int level;  // edges chosen so far
};

// Dynamic array-based binary Min-Heap of Node* (replaces library priority queue)
class MinHeap {
    Node** data;
    int sz;
    int cap;
    void grow() {
        int newCap = cap * 2;
        Node** nd = new Node*[newCap];
        for (int i = 0; i < sz; ++i) nd[i] = data[i];
        delete[] data;
        data = nd;
        cap = newCap;
    }
public:
    MinHeap(int initialCap = 64) : sz(0), cap(initialCap) {
        data = new Node*[cap];
    }
    ~MinHeap() {
        for (int i = 0; i < sz; ++i) delete data[i];
        delete[] data;
    }
    bool empty() const { return sz == 0; }
    void push(Node* node) {
        if (sz == cap) grow();
        int i = sz++;
        data[i] = node;
        while (i > 0) {
            int p = (i - 1) / 2;
            if (data[p]->cost <= data[i]->cost) break;
            Node* tmp = data[p]; data[p] = data[i]; data[i] = tmp;
            i = p;
        }
    }
    Node* pop() {
        Node* top = data[0];
        data[0] = data[--sz];
        int i = 0;
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, smallest = i;
            if (l < sz && data[l]->cost < data[smallest]->cost) smallest = l;
            if (r < sz && data[r]->cost < data[smallest]->cost) smallest = r;
            if (smallest == i) break;
            Node* tmp = data[i]; data[i] = data[smallest]; data[smallest] = tmp;
            i = smallest;
        }
        return top;
    }
};

// Reduce rows and columns in-place, returning total reduction cost
int reduceMatrix(int m[MAXN][MAXN], int n) {
    int reduction = 0;
    for (int i = 0; i < n; ++i) {
        int rmin = INF;
        for (int j = 0; j < n; ++j)
            if (m[i][j] < rmin) rmin = m[i][j];
        if (rmin != INF && rmin > 0) {
            reduction += rmin;
            for (int j = 0; j < n; ++j)
                if (m[i][j] != INF) m[i][j] -= rmin;
        }
    }
    for (int j = 0; j < n; ++j) {
        int cmin = INF;
        for (int i = 0; i < n; ++i)
            if (m[i][j] < cmin) cmin = m[i][j];
        if (cmin != INF && cmin > 0) {
            reduction += cmin;
            for (int i = 0; i < n; ++i)
                if (m[i][j] != INF) m[i][j] -= cmin;
        }
    }
    return reduction;
}

struct TSPResult {
    int bestCost;
    int bestPath[MAXN + 1];
    int pathLen;
    long nodesExpanded;
};

TSPResult solveTSP_BnB(const int orig[MAXN][MAXN], int n) {
    TSPResult res;
    res.bestCost = INF;
    res.pathLen = 0;
    res.nodesExpanded = 0;
    if (n <= 1) {
        res.bestCost = 0;
        res.bestPath[0] = 0;
        res.pathLen = 1;
        res.nodesExpanded = 1;
        return res;
    }

    MinHeap pq(256);
    Node* root = new Node();
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j)
            root->reduced[i][j] = (i == j) ? INF : orig[i][j];
    }
    root->cost = reduceMatrix(root->reduced, n);
    root->path[0] = 0;
    root->pathLen = 1;
    root->vertex = 0;
    root->level = 0;
    pq.push(root);

    while (!pq.empty()) {
        Node* cur = pq.pop();
        if (cur->cost >= res.bestCost) {
            delete cur;
            continue; // prune non-promising branch
        }
        ++res.nodesExpanded;

        if (cur->level == n - 1) {
            int backCost = orig[cur->vertex][0];
            if (backCost < INF) {
                int total = 0;
                for (int i = 0; i < n - 1; ++i)
                    total += orig[cur->path[i]][cur->path[i + 1]];
                total += backCost;
                if (total < res.bestCost) {
                    res.bestCost = total;
                    for (int i = 0; i < cur->pathLen; ++i) res.bestPath[i] = cur->path[i];
                    res.bestPath[cur->pathLen] = 0;
                    res.pathLen = cur->pathLen + 1;
                }
            }
            delete cur;
            continue;
        }

        for (int nxt = 0; nxt < n; ++nxt) {
            if (cur->reduced[cur->vertex][nxt] == INF) continue;
            Node* child = new Node();
            for (int r = 0; r < n; ++r)
                for (int c = 0; c < n; ++c)
                    child->reduced[r][c] = cur->reduced[r][c];
            int edgeRed = child->reduced[cur->vertex][nxt];
            // Block outgoing row, incoming column, and premature return to city 0
            for (int k = 0; k < n; ++k) {
                child->reduced[cur->vertex][k] = INF;
                child->reduced[k][nxt] = INF;
            }
            child->reduced[nxt][0] = INF;
            child->cost = cur->cost + edgeRed + reduceMatrix(child->reduced, n);
            if (child->cost < res.bestCost) {
                for (int i = 0; i < cur->pathLen; ++i) child->path[i] = cur->path[i];
                child->path[cur->pathLen] = nxt;
                child->pathLen = cur->pathLen + 1;
                child->vertex = nxt;
                child->level = cur->level + 1;
                pq.push(child);
            } else {
                delete child;
            }
        }
        delete cur;
    }
    return res;
}

// Recursive permutation search for straightforward brute-force TSP (replaces library permutation helper)
void bruteForceRec(const int orig[MAXN][MAXN], int n, int* perm, int idx, TSPResult& res) {
    if (idx == n - 1) {
        ++res.nodesExpanded;
        int curCost = orig[0][perm[0]];
        if (curCost >= INF) return;
        for (int i = 0; i < n - 2; ++i) {
            if (orig[perm[i]][perm[i + 1]] >= INF) return;
            curCost += orig[perm[i]][perm[i + 1]];
        }
        if (orig[perm[n - 2]][0] >= INF) return;
        curCost += orig[perm[n - 2]][0];
        if (curCost < res.bestCost) {
            res.bestCost = curCost;
            res.bestPath[0] = 0;
            for (int i = 0; i < n - 1; ++i) res.bestPath[i + 1] = perm[i];
            res.bestPath[n] = 0;
            res.pathLen = n + 1;
        }
        return;
    }
    for (int i = idx; i < n - 1; ++i) {
        int tmp = perm[idx]; perm[idx] = perm[i]; perm[i] = tmp;
        bruteForceRec(orig, n, perm, idx + 1, res);
        tmp = perm[idx]; perm[idx] = perm[i]; perm[i] = tmp;
    }
}

TSPResult solveTSP_BruteForce(const int orig[MAXN][MAXN], int n) {
    TSPResult res;
    res.bestCost = INF;
    res.pathLen = 0;
    res.nodesExpanded = 0;
    int perm[MAXN];
    for (int i = 1; i < n; ++i) perm[i - 1] = i;
    bruteForceRec(orig, n, perm, 0, res);
    return res;
}

void printPath(const int* p, int len) {
    for (int i = 0; i < len; ++i)
        std::cout << p[i] << (i + 1 < len ? " -> " : "");
}

int main() {
    std::cout << "=== Test Case 1: 4-City Classic Asymmetric Matrix ===\n";
    int c4[MAXN][MAXN] = {
        {INF, 10, 15, 20},
        {5, INF, 9, 10},
        {6, 13, INF, 12},
        {8, 8, 9, INF}
    };
    TSPResult bnb1 = solveTSP_BnB(c4, 4);
    TSPResult bf1 = solveTSP_BruteForce(c4, 4);
    std::cout << "B&B Cost=" << bnb1.bestCost << " Path: "; printPath(bnb1.bestPath, bnb1.pathLen);
    std::cout << " (nodes=" << bnb1.nodesExpanded << ") | BF Cost=" << bf1.bestCost
              << " (tours=" << bf1.nodesExpanded << ") | " << (bnb1.bestCost == bf1.bestCost ? "PASS" : "FAIL") << "\n\n";

    std::cout << "=== Test Case 2: 5-City Asymmetric Matrix ===\n";
    int c5[MAXN][MAXN] = {
        {INF, 20, 30, 10, 11},
        {15, INF, 16, 4, 2},
        {3, 5, INF, 2, 4},
        {19, 6, 18, INF, 3},
        {16, 4, 7, 16, INF}
    };
    TSPResult bnb2 = solveTSP_BnB(c5, 5);
    TSPResult bf2 = solveTSP_BruteForce(c5, 5);
    std::cout << "B&B Cost=" << bnb2.bestCost << " Path: "; printPath(bnb2.bestPath, bnb2.pathLen);
    std::cout << " (nodes=" << bnb2.nodesExpanded << ") | BF Cost=" << bf2.bestCost
              << " (tours=" << bf2.nodesExpanded << ") | " << (bnb2.bestCost == bf2.bestCost ? "PASS" : "FAIL") << "\n\n";

    std::cout << "=== Test Case 3: 2-City Boundary ===\n";
    int c2[MAXN][MAXN] = {
        {INF, 14},
        {9, INF}
    };
    TSPResult bnb3 = solveTSP_BnB(c2, 2);
    std::cout << "Cost=" << bnb3.bestCost << " (expected 23) | " << (bnb3.bestCost == 23 ? "PASS" : "FAIL") << "\n\n";

    std::cout << "=== Test Case 4: Unreachable Return Edge (No Tour) ===\n";
    int cNo[MAXN][MAXN] = {
        {INF, 5, INF},
        {INF, INF, 6},
        {INF, INF, INF}
    };
    TSPResult bnb4 = solveTSP_BnB(cNo, 3);
    std::cout << "Result: " << (bnb4.bestCost == INF ? "NO FEASIBLE TOUR (PASS)" : "FAIL") << "\n\n";

    std::cout << "=== Benchmark (ms): Branch-and-Bound vs Brute Force (random costs 5..60) ===\n";
    int sizes[5] = {4, 6, 8, 9, 10};
    for (int idx = 0; idx < 5; ++idx) {
        int n = sizes[idx];
        int mat[MAXN][MAXN];
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                mat[i][j] = (i == j) ? INF : randRange(5, 60);

        int repsB = (n <= 4) ? 20000 : ((n <= 6) ? 10000 : ((n <= 8) ? 4000 : ((n <= 9) ? 1000 : 500)));
        TSPResult rb;
        std::clock_t t0 = std::clock();
        for (int r = 0; r < repsB; ++r) rb = solveTSP_BnB(mat, n);
        std::clock_t t1 = std::clock();
        double bnbMs = (1000.0 * (t1 - t0) / CLOCKS_PER_SEC) / repsB;

        int repsF = (n <= 4) ? 40000 : ((n <= 6) ? 10000 : ((n <= 8) ? 300 : ((n <= 9) ? 30 : 4)));
        TSPResult rf;
        std::clock_t f0 = std::clock();
        for (int r = 0; r < repsF; ++r) rf = solveTSP_BruteForce(mat, n);
        std::clock_t f1 = std::clock();
        double bfMs = (1000.0 * (f1 - f0) / CLOCKS_PER_SEC) / repsF;

        if (rb.bestCost != rf.bestCost) std::cerr << "Mismatch!\n";
        std::cout << "N=" << n << " bnb_ms="; printFixed3(bnbMs);
        std::cout << " bnb_nodes=" << rb.nodesExpanded << " bf_ms="; printFixed3(bfMs);
        std::cout << " bf_tours=" << rf.nodesExpanded << " opt=" << rb.bestCost << "\n";
    }
    return 0;
}
