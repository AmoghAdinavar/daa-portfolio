# DAA Portfolio — Amogh Adinavar (456_AmoghAdinavar)

Responsive multi-page portfolio for the Semester III Design and Analysis of Algorithms (DAA) Theory and Laboratory course at KLE Technological University, Hubballi.

## Updates in This Edition (v2)
- **Light Yellow Banner:** Header banner updated across all 21 HTML pages to a soft light yellow gradient (`#fff9d6` to `#fef0b3`) with high-contrast charcoal typography (`#1f2421`) and forest-green accents (`#174c3c`).
- **Plain C++ Only:** All `C++17` labels and `-std=c++17` flags replaced with plain `C++`.
- **Zero STL in Lab Code (+ Open-Ended):** All 7 `.cpp` files rewritten using manual data structures and `<iostream>` + `<ctime>` only (`<iostream>` only for `lcs_diff_engine.cpp`), verified warning-free with `g++ -std=c++98 -O2 -Wall -Wextra -Wpedantic`. Skip Lists now compares against a hand-written balanced AVL Tree; TSP Branch-and-Bound uses a manual binary min-heap and recursive brute force.
- **Exact Guideline Order (1–11):** Lab pages reordered so `4. Sample Input & Output`, `5. Dry Run / Execution Trace`, and `6. Test Cases` match Section 2 of the submission guidelines, with standalone `References` sections added to Theory, Lab, and Open-Ended pages.
- **About Me Page Removed:** Removed the deleted profile page, stripped its top-bar navigation link from all 20 remaining HTML pages, removed its homepage card, and moved every `References` block cleanly inside the main card (with Lab Prev/Next navigation restored).
- **RollNo_Name & Course Code:** Added `456_AmoghAdinavar` branding and `[Add Theory Code]` / `[Add Lab Code]` slots. (In the 2024–25 ESA timetable, `24ECSC205` was DAA; confirm your 2026 Semester III codes on Contineo / syllabus before submitting.)

## Quick Find-and-Replace Before Submitting
Open `DAA-Portfolio-Classic` in VS Code, press `Ctrl+Shift+H`, and replace:
- `[Add Theory Code]` with your confirmed DAA Theory course code
- `[Add Lab Code]` with your confirmed Algorithms Lab course code
- `[Add Theory/Lab Code]` with both codes

## Folder Layout
- `index.html`, `introduction.html`, `open-ended-experiment.html`, `learning-reflections.html`
- `self-learning/self-learning.html`, `self-learning/theory/` (index + 7 modules), `self-learning/laboratory/` (index + 6 experiments)
- `cpp_sources/` — 7 standalone zero-STL C++ programs (`g++ -O2 -Wall -Wextra`)
- `js/script.js` — navigation dropdowns, mobile menu, search bar, and copy-code buttons
- `assets/images/.gitkeep` — place optional terminal screenshots here

## Hosting & Google Sites Embedding
1. Unzip and upload the **contents** of `DAA-Portfolio-Classic/` to GitHub Pages (public repo, `main` branch, `/root`) or Netlify Drop so lowercase `index.html` is at the root.
2. In Google Sites, open your page `456_AmoghAdinavar`, click **Pages -> + -> Full page embed -> By URL**, paste the live `https://` URL, and publish.
3. Upload `cpp_sources/*.cpp` to Google Drive or GitHub with **"Anyone with the link can view"** and paste each share link into the corresponding page's **References** section.
