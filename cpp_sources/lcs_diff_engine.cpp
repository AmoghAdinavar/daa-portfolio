#include <iostream>

enum DiffType { DIFF_EQUAL = 0, DIFF_REMOVED = 1, DIFF_ADDED = 2 };

struct DiffEntry {
    DiffType type;
    int oldLine;
    int newLine;
    const char* text;
};

int strLen(const char* s) {
    int n = 0;
    while (s[n] != '\0') ++n;
    return n;
}

bool strEqual(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return false;
        ++i;
    }
    return a[i] == b[i];
}

int maxInt(int a, int b) { return a > b ? a : b; }

void printFixed1(double val) {
    long scaled = static_cast<long>(val * 10.0 + 0.5);
    std::cout << (scaled / 10) << "." << (scaled % 10);
}

// Compute DP LCS length table of size (m+1) x (n+1)
int** buildLCSTable(const char** A, int m, const char** B, int n) {
    int** dp = new int*[m + 1];
    for (int i = 0; i <= m; ++i) {
        dp[i] = new int[n + 1];
        for (int j = 0; j <= n; ++j) dp[i][j] = 0;
    }
    for (int i = 1; i <= m; ++i) {
        for (int j = 1; j <= n; ++j) {
            if (strEqual(A[i - 1], B[j - 1]))
                dp[i][j] = dp[i - 1][j - 1] + 1;
            else
                dp[i][j] = maxInt(dp[i - 1][j], dp[i][j - 1]);
        }
    }
    return dp;
}

void freeLCSTable(int** dp, int m) {
    for (int i = 0; i <= m; ++i) delete[] dp[i];
    delete[] dp;
}

// Backtrack through DP table to construct unified line-by-line diff
int generateDiff(const char** A, int m, const char** B, int n, int** dp, DiffEntry* diff) {
    int i = m, j = n, len = 0;
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && strEqual(A[i - 1], B[j - 1])) {
            diff[len].type = DIFF_EQUAL; diff[len].oldLine = i; diff[len].newLine = j; diff[len].text = A[i - 1];
            ++len; --i; --j;
        } else if (j > 0 && (i == 0 || dp[i][j - 1] >= dp[i - 1][j])) {
            diff[len].type = DIFF_ADDED; diff[len].oldLine = -1; diff[len].newLine = j; diff[len].text = B[j - 1];
            ++len; --j;
        } else {
            diff[len].type = DIFF_REMOVED; diff[len].oldLine = i; diff[len].newLine = -1; diff[len].text = A[i - 1];
            ++len; --i;
        }
    }
    // Reverse in-place
    for (int l = 0, r = len - 1; l < r; ++l, --r) {
        DiffEntry tmp = diff[l]; diff[l] = diff[r]; diff[r] = tmp;
    }
    return len;
}

void printSummary(const char* label, const char** A, int m, const char** B, int n, bool showLines) {
    int** dp = buildLCSTable(A, m, B, n);
    DiffEntry* diff = new DiffEntry[m + n + 1];
    int diffLen = generateDiff(A, m, B, n, dp, diff);
    int lcsLen = dp[m][n];
    int added = 0, removed = 0;
    for (int k = 0; k < diffLen; ++k) {
        if (diff[k].type == DIFF_ADDED) ++added;
        if (diff[k].type == DIFF_REMOVED) ++removed;
    }
    int maxLen = maxInt(m, n);
    double sim = (maxLen == 0) ? 100.0 : (100.0 * lcsLen / static_cast<double>(maxLen));
    std::cout << label << " | LCS=" << lcsLen << " | +Added=" << added
              << " | -Removed=" << removed << " | Similarity=";
    printFixed1(sim);
    std::cout << "%\n";
    if (showLines) {
        for (int k = 0; k < diffLen; ++k) {
            if (diff[k].type == DIFF_EQUAL)   std::cout << "  " << diff[k].text << "\n";
            if (diff[k].type == DIFF_REMOVED) std::cout << "- " << diff[k].text << "\n";
            if (diff[k].type == DIFF_ADDED)   std::cout << "+ " << diff[k].text << "\n";
        }
        std::cout << "\n";
    }
    delete[] diff;
    freeLCSTable(dp, m);
}

int main() {
    std::cout << "=== TC1: Source Code Revision (Modified, Inserted & Deleted Lines) ===\n";
    const char* oldCode[6] = {
        "#include <iostream>",
        "int main() {",
        "    int x = 10;",
        "    std::cout << x;",
        "    return 0;",
        "}"
    };
    const char* newCode[7] = {
        "#include <iostream>",
        "int main() {",
        "    int x = 20;",
        "    int y = 5;",
        "    std::cout << (x + y);",
        "    return 0;",
        "}"
    };
    printSummary("TC1 Code Diff", oldCode, 6, newCode, 7, true);

    std::cout << "=== Positive & Negative Validation Cases ===\n";
    printSummary("TC2 Identical Files (Positive)", oldCode, 6, oldCode, 6, false);
    const char* dA[2] = {"int a = 1;", "int b = 2;"};
    const char* dB[2] = {"float p = 3.1;", "char q = 'z';"};
    printSummary("TC3 Completely Different (Negative)", dA, 2, dB, 2, false);
    const char* eOne[1] = {"int main() {}"};
    printSummary("TC4 Empty vs Non-Empty (Boundary)", 0, 0, eOne, 1, false);
    printSummary("TC5 Both Empty (Boundary)", 0, 0, 0, 0, false);
    const char* wA[1] = {"int sum = 0;"};
    const char* wB[1] = {"int Sum = 0;"};
    printSummary("TC6 Whitespace/Case Sensitive (Negative)", wA, 1, wB, 1, false);
    return 0;
}
