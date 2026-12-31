# Rules for AI coding assistants

This is a **data-structures course project**. The grade depends on showing the course's data structures, so these rules come before convenience.

## Hard rules

1. **No STL containers or algorithms in `include/ds`, `include/core` or `src/TeachingSystem.cpp`.**
   Not allowed: `std::vector`, `std::list`, `std::map`, `std::unordered_map`, `std::set`, `std::queue`, `std::stack`, `std::priority_queue`, `std::sort`, `std::find`, …
   Allowed: `std::string`, iostream/fstream/sstream, `<random>`, `<cmath>`, `<chrono>`, `<functional>`, `<utility>`.
   Use the structures in `include/ds/` instead. If one is missing, write it there (with tests) rather than reaching for the STL.
2. **Keep the textbook algorithms recognisable.** Quick sort uses 挖坑法 partition; Shell sort halves the gap; the sparse matrix keeps triplets in row-major order with `rpos` and uses 快速转置 (num/cpot); topological sort uses a stack; critical path computes ve then vl. Do not swap them for "better" library versions. Comments may name the Chinese term.
3. **Every new data structure or algorithm gets a test** in `tests/test_main.cpp`. Prefer test cases taken from the course homework or slides, with the expected answer from the book.
4. **Every new feature must say which structure it uses**: update the two tables in `README.md` and the matching section of `docs/design.md`.
5. `./build/unit_tests` must pass and `./build/smart_teaching --demo` must run before any commit. Build with `-Wall -Wextra` and no warnings.
6. Interface text is Chinese with short English hints. Code, identifiers and commit messages are English.
7. The data files in `data/` are CSV. Changing a column means updating both `Storage.cpp` save and load, and the round-trip test.

## Where things are

- `include/ds/*.h`: templates (SeqList, LinkedList, LinkedStack, CircularQueue, PriorityQueue, SparseMatrix, AVLTree, HashMap, Graph, Huffman, Sort, Search).
- `include/core/TeachingSystem.h`: the whole application API. The CLI (`src/main.cpp`) only calls this API.
- `src/Generator.cpp`: deterministic sample data (seed 2026). Requirement: each course ≥ 3 teachers, ≥ 70 students.

## Good next tasks

- Teacher login vs student login (different menus).
- Course timetable with conflict check (graph colouring or interval sorting).
- B-tree or 二叉排序树 index on scores for range queries ("all students with DS ≥ 85").
- KMP (第4章 串) for searching inside homework submissions or notices.
- Export a class report (sorted table + statistics) to CSV/Markdown.
- Simple Qt or web front end that calls `TeachingSystem` (keep the core unchanged).
