# 智慧教学管理软件系统 · Smart Teaching Management System

Course project for 上海大学《数据结构与算法基础》(2026–27).
C++17, no external libraries. **Every data structure is written by hand** in `include/ds/`; the STL containers and `std::sort` are not used in the core.

## Build and run

You need CMake 3.14+ and a C++17 compiler. Run every command from the project folder (the one with `CMakeLists.txt`).

**Windows:** see [RUN_ON_WINDOWS.md](RUN_ON_WINDOWS.md) for what to install and the exact steps. The commands below are for macOS and Linux.

```bash
cmake -S . -B build
cmake --build build
./build/unit_tests                 # ~500 checks, many from the course homework and exams
./build/smart_teaching --demo      # runs every feature once (good for 验收 and screenshots)
./build/smart_teaching --bench     # 性能指标: comparisons, moves and time of 6 sorts; ASL of searches
./build/smart_teaching             # interactive menu, data saved in ./data/
./build/smart_teaching --reset     # regenerate the sample data
```

## Web GUI

A browser version with separate admin, teacher and student logins. The C++ program is the back end: every page calls `TeachingSystem` through a small hand-written HTTP/JSON server, and each page shows a tag naming the data structure that answered it.

```bash
cmake -S . -B build && cmake --build build        # build the C++ program
./build/smart_teaching --serve                    # then open http://localhost:8088
```

The built pages are included in `web/dist`, so Node.js is not needed to run the program. After changing `web/src`, rebuild them with `cd web && npm install && npm run build` (Node.js 20.19+).

While working on the pages, keep `--serve` running and start `npm run dev` in `web/` as well, then open <http://localhost:5173> (changes appear at once).

| Role | Account | Password |
|---|---|---|
| 管理员 | `admin` | `123456` |
| 教师 | staff id, e.g. `T007` (数据结构) | `123456` |
| 学生 | student id, e.g. `25120008` | `123456` |

The button at the top right switches between Chinese and English. Interface text is written in Chinese in the pages; its English is in `web/src/en.js` (names, homework and notices are shown as entered).

Changes are saved to `data/` at once. Do not run the terminal menu and `--serve` on the same `data/` at the same time: the one that saves last wins. The shared password is for classroom demos only, so the server accepts connections from this computer only. `--port N` changes the port (for `npm run dev`, also change it in `web/vite.config.js`).

`bash scripts/smoke.sh` starts a temporary server and checks the main routes.

On Windows, follow [RUN_ON_WINDOWS.md](RUN_ON_WINDOWS.md).

## Requirements → features

| 要求 | Feature | Menu |
|---|---|---|
| (1) 数据结构的输入/输出 | CSV load/save of every table, keyboard input with validation, generated sample data | 11, `data/` |
| (2) 教师授课 | Courses, 3+ teachers per course, 学生评教 (rating) | 2, 3 |
| (2) 作业批改 | Assign → submit → grade **in FIFO order** | 5 |
| (2) 答疑/辅导 | Question queue, teacher answers in order | 5 |
| (2) 学生考勤记录 | Attendance per course and session, rate, absentees of one session | 4 |
| (2) 平时成绩管理 | Usual/exam/homework/attendance → total by an editable formula; **undo** | 6 |
| (2) 各科成绩, 不良记录, 获奖, 竞赛, 学术交流 | Per-student record list, GPA, honours score, violation severity | 1 |
| (2) 手机/邮件通知 | Notices by priority to SMS / email / app (simulated: written to `data/outbox_*.txt`) | 7 |
| (3) 模糊查找与精确查找 | Exact: id (AVL), name (hash), teacher id (binary search). Fuzzy: edit distance over all fields. Each result opens its full details | 8 |
| (4) 有序排列 | By GPA, course score, violation severity, honours, teacher evaluation, course count; 6 sort algorithms to choose from, with statistics | 9 |
| (5) ≥3 teachers per course, ≥70 students | Generator: 6 courses × 3 teachers, 80 students (70–1000 possible) | — |
| Extra | Web GUI: admin / teacher / student logins over the same C++ core (`--serve`) | all features above |
| Extra | Study plan: prerequisites as an AOE network → topological order and critical path | 3 |

## Data structures → course chapters

| Chapter | Structure (file) | Used for |
|---|---|---|
| 第2章 线性表 | `SeqList` 顺序表 | All entity tables (students, teachers, courses, scores…) |
| 第2章 线性表 | `LinkedList` 带头结点单链表 (尾插, 头插倒置) | Each student's awards/competitions/violations |
| 第3章 栈 | `LinkedStack` 链栈 | Undo of grade changes; formula evaluation (中缀→后缀, 双栈求值); topological sort |
| 第3章 队列 | `CircularQueue` 循环队列 | Homework grading queue and Q&A queue, **one of each per course**; BFS |
| 第5章 数组 | `SparseMatrix` 三元组 + rpos + 快速转置 | Attendance (students × sessions, ~7% non-zero) |
| 第6章 树 | `PriorityQueue` 堆 | Notices sent urgent-first; Huffman construction |
| 第6章 树 | `Huffman` 哈夫曼树 (2n−1 结点) | SMS compression statistics |
| 第7章 图 | `Graph` 邻接表, 拓扑排序, 关键路径 ve/vl, BFS | Course prerequisites, study plan |
| 第9章 查找 | `binarySearch` 折半查找 | Teacher by id |
| 第9章 查找 | `AVLTree` 平衡二叉树 | Student by id, ordered listing (中序遍历) |
| 第9章 查找 | `HashMap` 链地址法, BKDR 哈希, 再散列 | Student by name (duplicates allowed); login sessions of the web GUI |
| 第10章 排序 | `Sort.h`: 直接插入, 希尔, 冒泡, 快速 (挖坑法), 简单选择, 堆 | All orderings and the benchmark |
| (extra) | `editDistance` 动态规划 | Fuzzy search, UTF-8 aware |

## Layout

```
include/ds/     hand-written data structures (header-only templates)
include/core/   models, formula parser, TeachingSystem API
src/            TeachingSystem.cpp (features), Generator.cpp (sample data), Storage.cpp (CSV), Benchmark.cpp, main.cpp (CLI)
src/server/     HTTP server, JSON, API routes of the web GUI
web/            Vue 3 + Element Plus front end (npm)
scripts/        smoke.sh: end-to-end check of the API
tests/          unit tests
docs/           design.md (实施方案), report-outline.md (项目报告 structure)
```

## Team split (suggested, 4 people)

| Member | Part |
|---|---|
| A | 线性表, 栈, 队列; homework, Q&A, undo, formula |
| B | 稀疏矩阵, 哈夫曼, 堆; attendance, notifications |
| C | 查找 (AVL, hash, binary, fuzzy); search menu |
| D | 排序, 图; ordering, study plan, benchmark, report |

Developing with an AI assistant: read `AGENTS.md` first.
