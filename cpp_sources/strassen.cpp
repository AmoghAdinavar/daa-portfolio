#include <iostream>
#include <ctime>

// Simple linear congruential generator (replaces standard random library)
unsigned long rngState = 42UL;
int randRange(int lo, int hi) {
    rngState = rngState * 1103515245UL + 12345UL;
    unsigned long r = (rngState >> 16) & 0x7FFFUL;
    return lo + static_cast<int>(r % static_cast<unsigned long>(hi - lo + 1));
}

// Print double with 3 decimal places without I/O formatting library
void printFixed3(double val) {
    if (val < 0.0) {
        std::cout << "-";
        val = -val;
    }
    long scaled = static_cast<long>(val * 1000.0 + 0.5);
    long whole = scaled / 1000;
    long frac = scaled % 1000;
    std::cout << whole << ".";
    if (frac < 100) std::cout << "0";
    if (frac < 10) std::cout << "0";
    std::cout << frac;
}

// Allocate an n x n matrix initialized to 0 (replaces dynamic array container)
long** makeMatrix(int n) {
    long** mat = new long*[n];
    for (int i = 0; i < n; ++i) {
        mat[i] = new long[n];
        for (int j = 0; j < n; ++j) mat[i][j] = 0;
    }
    return mat;
}

// Free dynamically allocated n x n matrix
void freeMatrix(long** mat, int n) {
    for (int i = 0; i < n; ++i) delete[] mat[i];
    delete[] mat;
}

// Element-wise addition: C = A + B
void addMatrix(long** A, long** B, long** C, int n) {
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            C[i][j] = A[i][j] + B[i][j];
}

// Element-wise subtraction: C = A - B
void subMatrix(long** A, long** B, long** C, int n) {
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            C[i][j] = A[i][j] - B[i][j];
}

// Conventional O(n^3) matrix multiplication (cache-friendly i-k-j loop)
void multiplyNaive(long** A, long** B, long** C, int n) {
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            C[i][j] = 0;
    for (int i = 0; i < n; ++i) {
        for (int k = 0; k < n; ++k) {
            long aik = A[i][k];
            for (int j = 0; j < n; ++j)
                C[i][j] += aik * B[k][j];
        }
    }
}

// Recursive Strassen's multiplication (power-of-2 dimension required)
void strassenRec(long** A, long** B, long** C, int n, int leafThreshold) {
    if (n == 1) {
        C[0][0] = A[0][0] * B[0][0];
        return;
    }
    if (n <= leafThreshold) {
        multiplyNaive(A, B, C, n);
        return;
    }

    int k = n / 2;
    long** A11 = makeMatrix(k); long** A12 = makeMatrix(k);
    long** A21 = makeMatrix(k); long** A22 = makeMatrix(k);
    long** B11 = makeMatrix(k); long** B12 = makeMatrix(k);
    long** B21 = makeMatrix(k); long** B22 = makeMatrix(k);

    for (int i = 0; i < k; ++i) {
        for (int j = 0; j < k; ++j) {
            A11[i][j] = A[i][j];         A12[i][j] = A[i][j + k];
            A21[i][j] = A[i + k][j];     A22[i][j] = A[i + k][j + k];
            B11[i][j] = B[i][j];         B12[i][j] = B[i][j + k];
            B21[i][j] = B[i + k][j];     B22[i][j] = B[i + k][j + k];
        }
    }

    long** M1 = makeMatrix(k); long** M2 = makeMatrix(k);
    long** M3 = makeMatrix(k); long** M4 = makeMatrix(k);
    long** M5 = makeMatrix(k); long** M6 = makeMatrix(k);
    long** M7 = makeMatrix(k);
    long** T1 = makeMatrix(k); long** T2 = makeMatrix(k);

    // 7 Strassen products instead of 8
    addMatrix(A11, A22, T1, k); addMatrix(B11, B22, T2, k); strassenRec(T1, T2, M1, k, leafThreshold);
    addMatrix(A21, A22, T1, k);                             strassenRec(T1, B11, M2, k, leafThreshold);
    subMatrix(B12, B22, T2, k);                             strassenRec(A11, T2, M3, k, leafThreshold);
    subMatrix(B21, B11, T2, k);                             strassenRec(A22, T2, M4, k, leafThreshold);
    addMatrix(A11, A12, T1, k);                             strassenRec(T1, B22, M5, k, leafThreshold);
    subMatrix(A21, A11, T1, k); addMatrix(B11, B12, T2, k); strassenRec(T1, T2, M6, k, leafThreshold);
    subMatrix(A12, A22, T1, k); addMatrix(B21, B22, T2, k); strassenRec(T1, T2, M7, k, leafThreshold);

    // Recombine quadrants into C
    for (int i = 0; i < k; ++i) {
        for (int j = 0; j < k; ++j) {
            C[i][j]         = M1[i][j] + M4[i][j] - M5[i][j] + M7[i][j];
            C[i][j + k]     = M3[i][j] + M5[i][j];
            C[i + k][j]     = M2[i][j] + M4[i][j];
            C[i + k][j + k] = M1[i][j] - M2[i][j] + M3[i][j] + M6[i][j];
        }
    }

    freeMatrix(A11, k); freeMatrix(A12, k); freeMatrix(A21, k); freeMatrix(A22, k);
    freeMatrix(B11, k); freeMatrix(B12, k); freeMatrix(B21, k); freeMatrix(B22, k);
    freeMatrix(M1, k);  freeMatrix(M2, k);  freeMatrix(M3, k);  freeMatrix(M4, k);
    freeMatrix(M5, k);  freeMatrix(M6, k);  freeMatrix(M7, k);
    freeMatrix(T1, k);  freeMatrix(T2, k);
}

// Handles arbitrary square size n by zero-padding up to next power of 2
void multiplyStrassen(long** A, long** B, long** C, int n, int leafThreshold) {
    if (n <= 0) return;
    int m = 1;
    while (m < n) m <<= 1;
    if (m == n) {
        strassenRec(A, B, C, n, leafThreshold);
        return;
    }
    long** pA = makeMatrix(m);
    long** pB = makeMatrix(m);
    long** pC = makeMatrix(m);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            pA[i][j] = A[i][j];
            pB[i][j] = B[i][j];
        }
    }
    strassenRec(pA, pB, pC, m, leafThreshold);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            C[i][j] = pC[i][j];
    freeMatrix(pA, m);
    freeMatrix(pB, m);
    freeMatrix(pC, m);
}

bool matricesEqual(long** X, long** Y, int n) {
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (X[i][j] != Y[i][j]) return false;
    return true;
}

void printMatrix(long** M, int n) {
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            long v = M[i][j];
            if (v >= 0 && v < 10) std::cout << "   ";
            else if (v >= -9 && v < 100) std::cout << "  ";
            else if (v >= -99 && v < 1000) std::cout << " ";
            std::cout << v << " ";
        }
        std::cout << "\n";
    }
}

int main() {
    std::cout << "=== Test Case 1: 2x2 Standard Dry-Run Matrix ===\n";
    long** A2 = makeMatrix(2); long** B2 = makeMatrix(2);
    long** S2 = makeMatrix(2); long** N2 = makeMatrix(2);
    A2[0][0] = 1; A2[0][1] = 3; A2[1][0] = 7; A2[1][1] = 5;
    B2[0][0] = 6; B2[0][1] = 8; B2[1][0] = 4; B2[1][1] = 2;
    multiplyStrassen(A2, B2, S2, 2, 1);
    multiplyNaive(A2, B2, N2, 2);
    printMatrix(S2, 2);
    std::cout << "Matches Naive: " << (matricesEqual(S2, N2, 2) ? "PASS" : "FAIL") << "\n\n";
    freeMatrix(A2, 2); freeMatrix(B2, 2); freeMatrix(S2, 2); freeMatrix(N2, 2);

    std::cout << "=== Test Case 2: 1x1 Boundary ===\n";
    long** A1 = makeMatrix(1); long** B1 = makeMatrix(1); long** S1 = makeMatrix(1);
    A1[0][0] = -7; B1[0][0] = 6;
    multiplyStrassen(A1, B1, S1, 1, 1);
    std::cout << "Result: " << S1[0][0] << " | Expected: -42 | "
              << (S1[0][0] == -42 ? "PASS" : "FAIL") << "\n\n";
    freeMatrix(A1, 1); freeMatrix(B1, 1); freeMatrix(S1, 1);

    std::cout << "=== Test Case 3: 3x3 Non-Power-of-2 Padding ===\n";
    long** A3 = makeMatrix(3); long** B3 = makeMatrix(3);
    long** S3 = makeMatrix(3); long** N3 = makeMatrix(3);
    int vA3[3][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    int vB3[3][3] = {{9, 8, 7}, {6, 5, 4}, {3, 2, 1}};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) { A3[i][j] = vA3[i][j]; B3[i][j] = vB3[i][j]; }
    multiplyStrassen(A3, B3, S3, 3, 1);
    multiplyNaive(A3, B3, N3, 3);
    printMatrix(S3, 3);
    std::cout << "Matches Naive: " << (matricesEqual(S3, N3, 3) ? "PASS" : "FAIL") << "\n\n";
    freeMatrix(A3, 3); freeMatrix(B3, 3); freeMatrix(S3, 3); freeMatrix(N3, 3);

    std::cout << "=== Test Case 4: Zero Matrix ===\n";
    long** Z4 = makeMatrix(4); long** R4 = makeMatrix(4);
    long** S4 = makeMatrix(4); long** N4 = makeMatrix(4);
    int vR4[4][4] = {{1, -2, 3, -4}, {5, 6, -7, 8}, {0, 1, 2, 3}, {-1, -2, -3, -4}};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) R4[i][j] = vR4[i][j];
    multiplyStrassen(R4, Z4, S4, 4, 1);
    std::cout << "Zero Check: " << (matricesEqual(S4, Z4, 4) ? "PASS" : "FAIL") << "\n\n";

    std::cout << "=== Test Case 5: Negative & Mixed 4x4 ===\n";
    long** B4 = makeMatrix(4);
    int vB4[4][4] = {{2, 0, -1, 3}, {-4, 5, 1, 0}, {3, -2, 4, 1}, {1, 2, -3, 5}};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) B4[i][j] = vB4[i][j];
    multiplyStrassen(R4, B4, S4, 4, 1);
    multiplyNaive(R4, B4, N4, 4);
    std::cout << "Mixed 4x4 Check: " << (matricesEqual(S4, N4, 4) ? "PASS" : "FAIL") << "\n\n";
    freeMatrix(Z4, 4); freeMatrix(R4, 4); freeMatrix(B4, 4); freeMatrix(S4, 4); freeMatrix(N4, 4);

    std::cout << "=== Benchmark (ms): Naive vs Pure Strassen vs Strassen(leaf=64) ===\n";
    int sizes[6] = {16, 32, 64, 128, 256, 512};
    for (int idx = 0; idx < 6; ++idx) {
        int n = sizes[idx];
        long** A = makeMatrix(n); long** B = makeMatrix(n);
        long** CN = makeMatrix(n); long** CS = makeMatrix(n);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                A[i][j] = randRange(-9, 9);
                B[i][j] = randRange(-9, 9);
            }

        int repsNaive = (n <= 16) ? 10000 : ((n <= 32) ? 2000 : ((n <= 64) ? 300 : ((n <= 128) ? 30 : ((n <= 256) ? 5 : 2))));
        std::clock_t t0 = std::clock();
        for (int r = 0; r < repsNaive; ++r) multiplyNaive(A, B, CN, n);
        std::clock_t t1 = std::clock();
        double ms_naive = (1000.0 * (t1 - t0) / CLOCKS_PER_SEC) / repsNaive;

        double ms_pure = -1.0;
        if (n <= 128) {
            int repsPure = (n <= 16) ? 20 : ((n <= 32) ? 5 : 1);
            std::clock_t p0 = std::clock();
            for (int r = 0; r < repsPure; ++r) multiplyStrassen(A, B, CS, n, 1);
            std::clock_t p1 = std::clock();
            ms_pure = (1000.0 * (p1 - p0) / CLOCKS_PER_SEC) / repsPure;
            if (!matricesEqual(CN, CS, n)) std::cerr << "Mismatch!\n";
        }

        int repsHyb = (n <= 16) ? 10000 : ((n <= 32) ? 2000 : ((n <= 64) ? 300 : ((n <= 128) ? 30 : ((n <= 256) ? 5 : 2))));
        std::clock_t s0 = std::clock();
        for (int r = 0; r < repsHyb; ++r) multiplyStrassen(A, B, CS, n, 64);
        std::clock_t s1 = std::clock();
        double ms_hyb = (1000.0 * (s1 - s0) / CLOCKS_PER_SEC) / repsHyb;
        if (!matricesEqual(CN, CS, n)) std::cerr << "Mismatch!\n";

        std::cout << "n=" << n << " naive="; printFixed3(ms_naive);
        std::cout << " pure="; printFixed3(ms_pure);
        std::cout << " hybrid64="; printFixed3(ms_hyb);
        std::cout << "\n";

        freeMatrix(A, n); freeMatrix(B, n); freeMatrix(CN, n); freeMatrix(CS, n);
    }
    return 0;
}
