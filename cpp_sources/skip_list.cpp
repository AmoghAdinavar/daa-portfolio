#include <iostream>
#include <ctime>

const int SENTINEL_MIN = -2147483647;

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

// Simple LCG PRNG (replaces standard random library)
struct SimpleRNG {
    unsigned long state;
    SimpleRNG(unsigned long seed) : state(seed) {}
    float nextFloat() {
        state = state * 1103515245UL + 12345UL;
        return static_cast<float>((state >> 16) & 0x7FFFUL) / 32768.0f;
    }
    int nextInt(int lo, int hi) {
        state = state * 1103515245UL + 12345UL;
        unsigned long r = (state >> 16) & 0x7FFFUL;
        return lo + static_cast<int>(r % static_cast<unsigned long>(hi - lo + 1));
    }
};

struct SkipNode {
    int key;
    int level;
    SkipNode** forward;
    SkipNode(int k, int lvl) : key(k), level(lvl) {
        forward = new SkipNode*[lvl + 1];
        for (int i = 0; i <= lvl; ++i) forward[i] = 0;
    }
    ~SkipNode() {
        delete[] forward;
    }
};

class SkipList {
    int maxLevel;
    float p;
    int currentLevel;
    SkipNode* header;
    SkipNode** update;
    SimpleRNG rng;

    int randomLevel() {
        int lvl = 0;
        while (rng.nextFloat() < p && lvl < maxLevel) ++lvl;
        return lvl;
    }

public:
    SkipList(int maxLvl, float prob, unsigned long seed)
        : maxLevel(maxLvl), p(prob), currentLevel(0),
          header(new SkipNode(SENTINEL_MIN, maxLvl)), rng(seed) {
        update = new SkipNode*[maxLvl + 1];
    }

    ~SkipList() {
        SkipNode* cur = header;
        while (cur != 0) {
            SkipNode* nxt = cur->forward[0];
            delete cur;
            cur = nxt;
        }
        delete[] update;
    }

    bool search(int key, int* stepsOut) const {
        SkipNode* cur = header;
        int steps = 0;
        for (int i = currentLevel; i >= 0; --i) {
            while (cur->forward[i] != 0 && cur->forward[i]->key < key) {
                cur = cur->forward[i];
                ++steps;
            }
        }
        cur = cur->forward[0];
        if (stepsOut != 0) *stepsOut = steps;
        return (cur != 0 && cur->key == key);
    }

    void insert(int key) {
        for (int i = 0; i <= maxLevel; ++i) update[i] = 0;
        SkipNode* cur = header;
        for (int i = currentLevel; i >= 0; --i) {
            while (cur->forward[i] != 0 && cur->forward[i]->key < key)
                cur = cur->forward[i];
            update[i] = cur;
        }
        cur = cur->forward[0];
        if (cur != 0 && cur->key == key) return; // avoid duplicate keys

        int newLvl = randomLevel();
        if (newLvl > currentLevel) {
            for (int i = currentLevel + 1; i <= newLvl; ++i)
                update[i] = header;
            currentLevel = newLvl;
        }
        SkipNode* node = new SkipNode(key, newLvl);
        for (int i = 0; i <= newLvl; ++i) {
            node->forward[i] = update[i]->forward[i];
            update[i]->forward[i] = node;
        }
    }

    bool remove(int key) {
        for (int i = 0; i <= maxLevel; ++i) update[i] = 0;
        SkipNode* cur = header;
        for (int i = currentLevel; i >= 0; --i) {
            while (cur->forward[i] != 0 && cur->forward[i]->key < key)
                cur = cur->forward[i];
            update[i] = cur;
        }
        cur = cur->forward[0];
        if (cur == 0 || cur->key != key) return false;

        for (int i = 0; i <= currentLevel; ++i) {
            if (update[i]->forward[i] != cur) break;
            update[i]->forward[i] = cur->forward[i];
        }
        delete cur;
        while (currentLevel > 0 && header->forward[currentLevel] == 0) --currentLevel;
        return true;
    }

    void display() const {
        for (int i = currentLevel; i >= 0; --i) {
            SkipNode* node = header->forward[i];
            std::cout << "L" << i << ": ";
            while (node != 0) {
                std::cout << node->key << " -> ";
                node = node->forward[i];
            }
            std::cout << "NULL\n";
        }
    }
};

// Manual AVL Tree (balanced BST) for fair comparison — replaces ordered tree container
struct AVLNode {
    int key;
    int height;
    AVLNode* left;
    AVLNode* right;
    AVLNode(int k) : key(k), height(1), left(0), right(0) {}
};

class AVLTree {
    AVLNode* root;

    static int h(AVLNode* n) { return n ? n->height : 0; }
    static int maxI(int a, int b) { return a > b ? a : b; }
    static int bf(AVLNode* n) { return n ? h(n->left) - h(n->right) : 0; }

    static AVLNode* rotateRight(AVLNode* y) {
        AVLNode* x = y->left;
        AVLNode* t2 = x->right;
        x->right = y;
        y->left = t2;
        y->height = 1 + maxI(h(y->left), h(y->right));
        x->height = 1 + maxI(h(x->left), h(x->right));
        return x;
    }
    static AVLNode* rotateLeft(AVLNode* x) {
        AVLNode* y = x->right;
        AVLNode* t2 = y->left;
        y->left = x;
        x->right = t2;
        x->height = 1 + maxI(h(x->left), h(x->right));
        y->height = 1 + maxI(h(y->left), h(y->right));
        return y;
    }
    static AVLNode* insertRec(AVLNode* node, int key) {
        if (!node) return new AVLNode(key);
        if (key < node->key) node->left = insertRec(node->left, key);
        else if (key > node->key) node->right = insertRec(node->right, key);
        else return node;

        node->height = 1 + maxI(h(node->left), h(node->right));
        int balance = bf(node);
        if (balance > 1 && key < node->left->key) return rotateRight(node);
        if (balance < -1 && key > node->right->key) return rotateLeft(node);
        if (balance > 1 && key > node->left->key) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (balance < -1 && key < node->right->key) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }
        return node;
    }
    static void freeTree(AVLNode* node) {
        if (!node) return;
        freeTree(node->left);
        freeTree(node->right);
        delete node;
    }

public:
    AVLTree() : root(0) {}
    ~AVLTree() { freeTree(root); }
    void insert(int key) { root = insertRec(root, key); }
    bool search(int key) const {
        AVLNode* cur = root;
        while (cur != 0) {
            if (key == cur->key) return true;
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        return false;
    }
};

int main() {
    SkipList sl(6, 0.5f, 123UL);
    std::cout << "=== Test Case 1: Empty Skip List Search (Boundary) ===\n";
    std::cout << "Search 10 in empty: " << (sl.search(10, 0) ? "FOUND" : "NOT FOUND (PASS)") << "\n\n";

    std::cout << "=== Test Case 2: Insert {3, 6, 7, 9, 12, 19, 25} & Display ===\n";
    int initKeys[7] = {3, 6, 7, 9, 12, 19, 25};
    for (int i = 0; i < 7; ++i) sl.insert(initKeys[i]);
    sl.display();

    int steps = 0;
    std::cout << "\n=== Test Case 3: Search Existing (19) & Missing (15) ===\n";
    bool f19 = sl.search(19, &steps);
    std::cout << "Search 19: " << (f19 ? "FOUND" : "MISS") << " in " << steps << " horizontal hops\n";
    bool f15 = sl.search(15, &steps);
    std::cout << "Search 15: " << (f15 ? "FOUND" : "MISS") << " in " << steps << " horizontal hops\n\n";

    std::cout << "=== Test Case 4: Duplicate Insert (12) & Delete (7, 99) ===\n";
    sl.insert(12);
    std::cout << "Delete 7:  " << (sl.remove(7) ? "DELETED (PASS)" : "FAIL") << "\n";
    std::cout << "Delete 99: " << (!sl.remove(99) ? "NOT PRESENT (PASS)" : "FAIL") << "\n";
    std::cout << "Search 7 after delete: " << (!sl.search(7, 0) ? "NOT FOUND (PASS)" : "FAIL") << "\n\n";

    std::cout << "=== Benchmark (ms): SkipList vs Balanced AVL Tree (Insert + Search) ===\n";
    int sizes[5] = {1000, 5000, 10000, 25000, 50000};
    for (int idx = 0; idx < 5; ++idx) {
        int N = sizes[idx];
        SimpleRNG gen(99UL);
        int* keys = new int[N];
        for (int i = 0; i < N; ++i) keys[i] = gen.nextInt(1, N * 10);

        int reps = (N <= 1000) ? 100 : ((N <= 5000) ? 20 : ((N <= 10000) ? 10 : ((N <= 25000) ? 5 : 4)));
        SkipList** slArr = new SkipList*[reps];
        AVLTree** avlArr = new AVLTree*[reps];
        for (int r = 0; r < reps; ++r) {
            slArr[r] = new SkipList(18, 0.5f, 42UL + static_cast<unsigned long>(r));
            avlArr[r] = new AVLTree();
        }
        std::clock_t t0 = std::clock();
        for (int r = 0; r < reps; ++r)
            for (int i = 0; i < N; ++i) slArr[r]->insert(keys[i]);
        std::clock_t t1 = std::clock();
        volatile int hits = 0;
        for (int r = 0; r < reps; ++r)
            for (int i = 0; i < N; ++i) if (slArr[r]->search(keys[i], 0)) ++hits;
        std::clock_t t2 = std::clock();

        std::clock_t r0 = std::clock();
        for (int r = 0; r < reps; ++r)
            for (int i = 0; i < N; ++i) avlArr[r]->insert(keys[i]);
        std::clock_t r1 = std::clock();
        volatile int rhits = 0;
        for (int r = 0; r < reps; ++r)
            for (int i = 0; i < N; ++i) if (avlArr[r]->search(keys[i])) ++rhits;
        std::clock_t r2 = std::clock();

        double slIns = (1000.0 * (t1 - t0) / CLOCKS_PER_SEC) / reps;
        double slSrch = (1000.0 * (t2 - t1) / CLOCKS_PER_SEC) / reps;
        double avlIns = (1000.0 * (r1 - r0) / CLOCKS_PER_SEC) / reps;
        double avlSrch = (1000.0 * (r2 - r1) / CLOCKS_PER_SEC) / reps;
        for (int r = 0; r < reps; ++r) { delete slArr[r]; delete avlArr[r]; }
        delete[] slArr; delete[] avlArr;

        std::cout << "N=" << N << " sl_ins="; printFixed3(slIns);
        std::cout << " sl_srch="; printFixed3(slSrch);
        std::cout << " avl_ins="; printFixed3(avlIns);
        std::cout << " avl_srch="; printFixed3(avlSrch);
        std::cout << "\n";
        delete[] keys;
    }
    return 0;
}
