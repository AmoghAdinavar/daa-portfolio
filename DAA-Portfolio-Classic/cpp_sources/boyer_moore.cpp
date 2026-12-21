#include <iostream>
#include <ctime>

unsigned long rngState = 101UL;
int randRange(int lo, int hi) {
    rngState = rngState * 1103515245UL + 12345UL;
    unsigned long r = (rngState >> 16) & 0x7FFFUL;
    return lo + static_cast<int>(r % static_cast<unsigned long>(hi - lo + 1));
}

int maxInt(int a, int b) { return a > b ? a : b; }

// Manual string length (replaces C string / string library)
int strLen(const char* s) {
    int len = 0;
    while (s[len] != '\0') ++len;
    return len;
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

// Preprocess bad-character last-occurrence table
void buildBadChar(const char* pat, int m, int bc[256]) {
    for (int i = 0; i < 256; ++i) bc[i] = -1;
    for (int i = 0; i < m; ++i)
        bc[static_cast<unsigned char>(pat[i])] = i;
}

// Preprocess strong good-suffix shift table
void buildGoodSuffix(const char* pat, int m, int* shift, int* bpos) {
    for (int k = 0; k <= m; ++k) { shift[k] = 0; bpos[k] = 0; }
    int i = m, j = m + 1;
    bpos[i] = j;
    while (i > 0) {
        while (j <= m && pat[i - 1] != pat[j - 1]) {
            if (shift[j] == 0) shift[j] = j - i;
            j = bpos[j];
        }
        --i; --j;
        bpos[i] = j;
    }
    j = bpos[0];
    for (i = 0; i <= m; ++i) {
        if (shift[i] == 0) shift[i] = j;
        if (i == j) j = bpos[j];
    }
}

int boyerMooreSearch(const char* text, int n, const char* pat, int m,
                     int* matches, int maxMatches, long& comps) {
    comps = 0;
    int matchCount = 0;
    if (m == 0 || m > n) return 0;

    int bc[256];
    int* shift = new int[m + 1];
    int* bpos = new int[m + 1];
    buildBadChar(pat, m, bc);
    buildGoodSuffix(pat, m, shift, bpos);

    int s = 0;
    while (s <= n - m) {
        int j = m - 1;
        while (j >= 0) {
            ++comps;
            if (pat[j] == text[s + j]) --j;
            else break;
        }
        if (j < 0) {
            if (matchCount < maxMatches) matches[matchCount] = s;
            ++matchCount;
            s += shift[0];
        } else {
            int bcShift = maxInt(1, j - bc[static_cast<unsigned char>(text[s + j])]);
            int gsShift = shift[j + 1];
            s += maxInt(bcShift, gsShift);
        }
    }
    delete[] shift;
    delete[] bpos;
    return matchCount;
}

int bruteForceSearch(const char* text, int n, const char* pat, int m,
                     int* matches, int maxMatches, long& comps) {
    comps = 0;
    int matchCount = 0;
    if (m == 0 || m > n) return 0;
    for (int s = 0; s <= n - m; ++s) {
        int j = 0;
        while (j < m) {
            ++comps;
            if (text[s + j] == pat[j]) ++j;
            else break;
        }
        if (j == m) {
            if (matchCount < maxMatches) matches[matchCount] = s;
            ++matchCount;
        }
    }
    return matchCount;
}

bool arraysEqual(const int* a, int na, const int* b, int nb) {
    if (na != nb) return false;
    for (int i = 0; i < na; ++i)
        if (a[i] != b[i]) return false;
    return true;
}

void runTest(const char* name, const char* text, const char* pat) {
    int n = strLen(text), m = strLen(pat);
    int bmMatches[64], bfMatches[64];
    long bmC = 0, bfC = 0;
    int bmCnt = boyerMooreSearch(text, n, pat, m, bmMatches, 64, bmC);
    int bfCnt = bruteForceSearch(text, n, pat, m, bfMatches, 64, bfC);

    std::cout << name << " | matches=[";
    for (int i = 0; i < bmCnt; ++i)
        std::cout << bmMatches[i] << (i + 1 < bmCnt ? "," : "");
    std::cout << "] | BM_comps=" << bmC << " BF_comps=" << bfC
              << " | " << (arraysEqual(bmMatches, bmCnt, bfMatches, bfCnt) ? "PASS" : "FAIL") << "\n";
}

int main() {
    std::cout << "=== Functional & Edge Test Cases ===\n";
    runTest("TC1 Standard", "ABAAABCDABCABCAB", "ABC");
    runTest("TC2 Overlapping", "AAAAAAA", "AAA");
    runTest("TC3 Not Found", "KLETECHUNIVERSITY", "ROVER");
    runTest("TC4 Pattern > Text", "HI", "HELLO");
    runTest("TC5 Empty Pattern", "ALGORITHMS", "");
    runTest("TC6 Good-Suffix Case", "HERE IS A SIMPLE EXAMPLE", "EXAMPLE");

    std::cout << "\n=== Benchmark (ms): Boyer-Moore vs Brute Force (Pattern len=12, random A-Z text) ===\n";
    const char* pat = "ALGORITHMICX";
    int m = strLen(pat);
    int sizes[5] = {10000, 50000, 100000, 250000, 500000};
    for (int idx = 0; idx < 5; ++idx) {
        int n = sizes[idx];
        char* text = new char[n + 1];
        for (int i = 0; i < n; ++i) text[i] = static_cast<char>('A' + randRange(0, 25));
        text[n] = '\0';
        for (int k = 0; k < m; ++k) {
            text[n / 2 + k] = pat[k];
            text[n - 100 + k] = pat[k];
        }

        int bmMatches[32], bfMatches[32];
        long bmC = 0, bfC = 0;
        int reps = (n <= 10000) ? 4000 : ((n <= 50000) ? 1000 : ((n <= 100000) ? 500 : ((n <= 250000) ? 200 : 100)));

        int bmCnt = 0;
        std::clock_t t0 = std::clock();
        for (int r = 0; r < reps; ++r)
            bmCnt = boyerMooreSearch(text, n, pat, m, bmMatches, 32, bmC);
        std::clock_t t1 = std::clock();
        double bmMs = (1000.0 * (t1 - t0) / CLOCKS_PER_SEC) / reps;

        int bfCnt = 0;
        std::clock_t b0 = std::clock();
        for (int r = 0; r < reps; ++r)
            bfCnt = bruteForceSearch(text, n, pat, m, bfMatches, 32, bfC);
        std::clock_t b1 = std::clock();
        double bfMs = (1000.0 * (b1 - b0) / CLOCKS_PER_SEC) / reps;

        if (!arraysEqual(bmMatches, bmCnt, bfMatches, bfCnt)) std::cerr << "Mismatch!\n";
        std::cout << "N=" << n << " bm_ms="; printFixed3(bmMs);
        std::cout << " bm_comps=" << bmC << " bf_ms="; printFixed3(bfMs);
        std::cout << " bf_comps=" << bfC << "\n";
        delete[] text;
    }
    return 0;
}
