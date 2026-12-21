#include <iostream>
#include <ctime>

void swapInt(int& a, int& b) {
    int tmp = a;
    a = b;
    b = tmp;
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

void printArrayGroup(const int* arr, int len) {
    std::cout << "{";
    for (int i = 0; i < len; ++i) {
        std::cout << arr[i];
        if (i + 1 < len) std::cout << ",";
    }
    std::cout << "}";
}

// Generate all permutations of arr[0..n-1] via backtracking swaps
void genPermutations(int* arr, int n, int idx, long& count, bool printOut, int printLimit) {
    if (idx == n) {
        ++count;
        if (printOut && count <= printLimit) {
            if (count > 1) std::cout << " ";
            printArrayGroup(arr, n);
        }
        return;
    }
    for (int i = idx; i < n; ++i) {
        swapInt(arr[idx], arr[i]);
        genPermutations(arr, n, idx + 1, count, printOut, printLimit);
        swapInt(arr[idx], arr[i]); // backtrack
    }
}

// Generate all r-combinations from arr[0..n-1] via backtracking
void genCombinations(const int* arr, int n, int r, int start, int* cur, int curLen,
                     long& count, bool printOut, int printLimit) {
    if (curLen == r) {
        ++count;
        if (printOut && count <= printLimit) {
            if (count > 1) std::cout << " ";
            printArrayGroup(cur, curLen);
        }
        return;
    }
    int need = r - curLen;
    for (int i = start; i <= n - need; ++i) {
        cur[curLen] = arr[i];
        genCombinations(arr, n, r, i + 1, cur, curLen + 1, count, printOut, printLimit);
    }
}

// Generate all subsets (power set) using bitmasking
void genSubsetsBitmask(const int* arr, int n, long& count, bool printOut, int printLimit) {
    long total = 1L << n;
    int buf[32];
    for (long mask = 0; mask < total; ++mask) {
        ++count;
        int sz = 0;
        for (int bit = 0; bit < n; ++bit) {
            if (mask & (1L << bit)) buf[sz++] = arr[bit];
        }
        if (printOut && count <= printLimit) {
            if (count > 1) std::cout << " ";
            printArrayGroup(buf, sz);
        }
    }
}

int main() {
    std::cout << "=== Test Case 1: Permutations of {1, 2, 3} ===\n";
    int p[3] = {1, 2, 3};
    long pCount = 0;
    genPermutations(p, 3, 0, pCount, true, 200);
    std::cout << "\nCount: " << pCount << " (expected 6)\n\n";

    std::cout << "=== Test Case 2: Combinations C(4, 2) from {1, 2, 3, 4} ===\n";
    int c[4] = {1, 2, 3, 4};
    int cur[4];
    long cCount = 0;
    genCombinations(c, 4, 2, 0, cur, 0, cCount, true, 200);
    std::cout << "\nCount: " << cCount << " (expected 6)\n\n";

    std::cout << "=== Test Case 3: Subsets (Power Set) of {1, 2, 3} ===\n";
    int s3[3] = {1, 2, 3};
    long sCount = 0;
    genSubsetsBitmask(s3, 3, sCount, true, 200);
    std::cout << "\nCount: " << sCount << " (expected 8)\n\n";

    std::cout << "=== Test Case 4: Boundary r=0 and r=n on {1,2,3} ===\n";
    cCount = 0;
    std::cout << "C(3,0) -> ";
    genCombinations(s3, 3, 0, 0, cur, 0, cCount, true, 200);
    std::cout << " | count: " << cCount << "\n";
    cCount = 0;
    std::cout << "C(3,3) -> ";
    genCombinations(s3, 3, 3, 0, cur, 0, cCount, true, 200);
    std::cout << " | count: " << cCount << "\n";

    std::cout << "\n=== Test Case 5: Special Case n=0 Subsets & r>n Combinations ===\n";
    sCount = 0;
    std::cout << "Subsets of {} -> ";
    genSubsetsBitmask(s3, 0, sCount, true, 200);
    std::cout << " | count: " << sCount << "\n";
    cCount = 0;
    int rBad = 5;
    if (rBad >= 0 && rBad <= 3)
        genCombinations(s3, 3, rBad, 0, cur, 0, cCount, true, 200);
    std::cout << "C(3,5) guarded count: " << cCount << " (expected 0)\n\n";

    std::cout << "=== Benchmark (ms): Permutations (n!) vs Subsets (2^n) vs Comb(n, n/2) ===\n";
    int sizes[5] = {6, 7, 8, 9, 10};
    for (int idx = 0; idx < 5; ++idx) {
        int n = sizes[idx];
        int arr[12];
        int cur2[12];
        for (int i = 0; i < n; ++i) arr[i] = i + 1;

        long cntP = 0, cntS = 0, cntC = 0;

        int repsP = (n <= 6) ? 5000 : ((n <= 7) ? 1000 : ((n <= 8) ? 100 : ((n <= 9) ? 15 : 3)));
        std::clock_t t0 = std::clock();
        for (int r = 0; r < repsP; ++r) {
            cntP = 0;
            genPermutations(arr, n, 0, cntP, false, 0);
        }
        std::clock_t t1 = std::clock();
        double msP = (1000.0 * (t1 - t0) / CLOCKS_PER_SEC) / repsP;

        int repsS = (n <= 8) ? 20000 : ((n <= 9) ? 10000 : 5000);
        std::clock_t s0 = std::clock();
        for (int r = 0; r < repsS; ++r) {
            cntS = 0;
            genSubsetsBitmask(arr, n, cntS, false, 0);
        }
        std::clock_t s1 = std::clock();
        double msS = (1000.0 * (s1 - s0) / CLOCKS_PER_SEC) / repsS;

        int repsC = (n <= 8) ? 20000 : ((n <= 9) ? 10000 : 5000);
        std::clock_t c0 = std::clock();
        for (int r = 0; r < repsC; ++r) {
            cntC = 0;
            genCombinations(arr, n, n / 2, 0, cur2, 0, cntC, false, 0);
        }
        std::clock_t c1 = std::clock();
        double msC = (1000.0 * (c1 - c0) / CLOCKS_PER_SEC) / repsC;

        std::cout << "n=" << n << " perm_cnt=" << cntP << " perm_ms="; printFixed3(msP);
        std::cout << " sub_cnt=" << cntS << " sub_ms="; printFixed3(msS);
        std::cout << " comb_cnt=" << cntC << " comb_ms="; printFixed3(msC);
        std::cout << "\n";
    }
    return 0;
}
