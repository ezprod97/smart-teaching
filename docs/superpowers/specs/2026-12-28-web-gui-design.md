# Web GUI for the Smart Teaching Management System — design

Date: 2026-12-28. Status: ready for approval.

## Intent

The project today is a terminal program. The team wants a finished-looking web application, close to the
reference app in `vue-school-manager/` (login page, dark-blue sidebar, searchable tables with add/edit
buttons and paging, charts), so the project can be demonstrated and graded as a product. It must start
without Claude: one command for the C++ back end, `npm` for the front end.

The grade depends on the hand-written data structures, so the web app must **use them, not replace them**.
Every request is answered by the existing C++ `core::TeachingSystem`; the browser only displays and sends.

## Goals

- Three logins, each with its own menu: **admin, teacher, student**.
- Every course requirement reachable from the GUI (see the README "Requirements → features" table).
- Each page shows a small tag naming the data structure and algorithm behind it, with its live cost where
  the core reports one (e.g. `AVL 树 · 比较 3 次`, `循环队列 FIFO`, `堆排序 · 比较 771 次 移动 837 次`).
- Every change is saved to `data/` immediately, in the existing CSV format.
- Runs on macOS and Windows (the README promises Windows).

## Non-goals

- Real security. Passwords are a demo feature (all `123456`), sent in plain text on localhost.
- Deployment to a server, HTTPS, multiple simultaneous users editing the same data safely.
- Replacing the terminal program. `--demo`, `--bench`, `--reset` and the menu keep working.

## Anti-goals (a failure even if it works)

- Business logic in JavaScript or in a database (the reference app's Django + SQLite approach). Sorting,
  searching, queues, GPA and totals are computed in C++ only.
- STL containers or algorithms in `include/ds`, `include/core` or `src/TeachingSystem.cpp` (AGENTS.md rule 1).
- A back end that needs anything installed beyond a C++17 compiler (no Python, no Boost, no third-party HTTP library).

## Approaches considered

1. **C++ HTTP server mode + Vue front end (chosen).** `smart_teaching --serve [--port 8088]` runs a small
   hand-written HTTP/JSON server that calls `TeachingSystem`. A separate Vue project calls it. Keeps all
   logic in the graded C++; costs ~300 lines of socket code that must build on POSIX and Winsock.
2. **C++ compiled to WebAssembly.** No server, but every teammate needs Emscripten, saving to `data/` is
   awkward, and debugging before a demo is harder. Rejected.
3. **Node server that runs the CLI per request and parses its printed text.** Fragile; breaks when any
   printed line changes. Rejected.

Front end: **Vue 3 + Element Plus + Vite** instead of the reference's Vue 2 + Element UI + vue-cli 3, which
are end-of-life and often fail to install on Node 20. Element Plus has the same table, form, menu and
pagination components, so the look matches. Charts: **ECharts** (as in the reference).

## Architecture

```
browser ──► Vite dev server :5173 ──proxy /api──► smart_teaching --serve :8088 ──► TeachingSystem ──► data/*.csv
```

- `npm run dev` in `web/` serves the UI; Vite proxies `/api/*` to `http://localhost:8088`, so there is no CORS.
- `npm run build` writes `web/dist/`. The C++ server also serves static files from `web/dist` (if present)
  for every non-`/api` path, so after a build **one command** runs the whole app:
  `./build/smart_teaching --serve` → open `http://localhost:8088`.

### C++ side

New files, outside the STL-free core:

- `src/server/Http.h/.cpp` — minimal HTTP/1.1 server: single-threaded accept loop (one request at a time,
  so `TeachingSystem` needs no locks), parses request line, headers, `Content-Length` body, query string
  (with `%XX` and `+` decoding, UTF-8 safe); writes status, `Content-Type`, `Content-Length`,
  `Connection: close`. `#ifdef _WIN32` uses Winsock (`WSAStartup`, link `ws2_32`), else POSIX sockets.
  Static-file serving for `web/dist` with correct MIME types and `index.html` fallback for client routes.
- `src/server/Json.h` — a tiny JSON writer (escaping `"` `\` and control chars; UTF-8 passed through) and a
  small reader sufficient for flat request bodies (objects of strings/numbers/booleans, one level of arrays).
- `src/server/Api.cpp` — route table: method + path → handler. Each handler calls `TeachingSystem` and
  returns `{ ok: true, data: ..., ds: "<structure tag>" }` or `{ ok: false, error: "<Chinese message>" }`.
- `src/main.cpp` — adds `--serve` and `--port N`; loads `data/` (generating it if missing), then runs the server.
- `CMakeLists.txt` — adds the server sources to `smart_teaching`; links `ws2_32` on Windows.

The server code may use `std::string`, streams and `std::vector` for socket plumbing (it is not the graded
core), but anything that is teaching logic goes through `TeachingSystem`. Session tokens are kept in our own
`ds::HashMap` (token → role + id), which is a natural, visible use of it.

### Core additions (with unit tests, per AGENTS.md rule 3)

The core lacks a few operations the GUI needs. Each is added to `TeachingSystem` using existing structures:

- `updateStudent(i, fields)` — edit name/major/class/phone/email; refreshes the name hash index.
- `removeRecord(i, title)` — wraps the `LinkedList::removeIf` the CLI already uses.
- `gradingQueueSnapshot()` / `qaQueueSnapshot()` — read the queue in order without dequeuing, so the page
  can show what is waiting.
- Course-scoped queues: see "Decided: one grading queue and one Q&A queue per course" below.

README tables and `docs/design.md` gain a "Web GUI" row/section (AGENTS.md rule 4).

### Auth

- `POST /api/login {role, id, password}`. Admin id `admin`; teachers log in by staff id (`T001`, found by
  折半查找); students by student id (found in the AVL tree). Password is `123456` for everyone; not stored.
- Returns a random token; the front end keeps it in `sessionStorage` and sends `Authorization: Bearer …`.
  Router guard redirects to `/login` without a token (as the reference does).
- The server checks role on every route: a teacher only sees and changes their own courses (`Course.teachers`
  contains their id), a student only their own data. Violations return 403.

### API (first cut; the builder may adjust names)

All JSON. `GET` for reads, `POST` for changes. Every successful change calls `computeAll()` where totals can
change, then `save(dataDir)`.

| Route | Who | Core call | ds tag |
|---|---|---|---|
| `GET /api/overview` | admin | counts, averages, top lists | various |
| `GET /api/students?q=&major=&page=&size=` | admin, teacher (own courses) | list / `studentsByName` / `studentIndex` | AVL / 哈希表 / 顺序表 |
| `GET /api/students/:id` | admin, teacher, self | `studentIndex` + `studentDetail` data | AVL · 比较 n 次 |
| `POST /api/students` / `POST /api/students/:id` | admin | add / `updateStudent` | AVL 插入 |
| `POST /api/students/:id/records`, `…/records/delete` | admin | `addRecord` / `removeRecord` | 单链表 |
| `GET /api/teachers`, `GET /api/teachers/:id` | admin | list / `teacherIndex` | 折半查找 |
| `POST /api/teachers/:id/evaluate {stars}` | student | `evaluateTeacher` | — |
| `GET /api/courses`, `GET /api/plan` | all | courses / `prerequisiteGraph`, topo order, ve/vl | 邻接表, 拓扑排序, 关键路径 |
| `GET /api/attendance?course=` | admin, teacher | matrix triplets, rates | 稀疏矩阵三元组 |
| `POST /api/attendance {course, session, sid, status}` | teacher | `markAttendance` | 稀疏矩阵 |
| `GET /api/attendance/absentees?course=&session=` | admin, teacher | `absenteesOfSession` | 快速转置 |
| `GET /api/homework?course=`, `POST /api/homework` | teacher | list / `assignHomework` | — |
| `POST /api/homework/:id/submit {content}` | student | `submitHomework` | 入队 |
| `GET /api/grading`, `POST /api/grading/next {grade, comment}` | teacher | snapshot / `gradeNext` | 循环队列 FIFO |
| `GET /api/questions`, `POST /api/questions {course, text}`, `POST /api/questions/next {answer}` | student / teacher | `askQuestion` / `answerNext` | 循环队列 FIFO |
| `GET /api/scores?course=`, `POST /api/scores {sid, course, usual, exam}`, `POST /api/scores/undo` | teacher | `setScore` / `undo` | 链栈 (undo depth) |
| `GET /api/formula`, `POST /api/formula {text}` | admin | `formula.text()`, `toPostfix()` / `setFormula` | 栈: 中缀→后缀 |
| `GET /api/search?q=&mode=exact-id/exact-name/teacher/fuzzy` | admin | the four lookups | AVL / 哈希 / 折半 / 编辑距离 |
| `GET /api/sort?target=students/teachers&key=&algo=&desc=&course=` | admin, teacher (own course) | `sortStudents` / `sortTeachers` + `SortStats` | 算法名 · 比较/移动/时间 |
| `GET /api/benchmark` | admin | same numbers as `--bench` | 6 种排序 |
| `POST /api/notices {title, body, priority, channels, target, course}`, `POST /api/notices/dispatch` | admin | `postNotice` / `dispatchAll` | 优先队列 + 哈夫曼 |
| `GET /api/notices/mine` | teacher, student | lines from `data/outbox_app.txt` addressed to them | — |
| `POST /api/data/reset`, `POST /api/data/save` | admin | `generate` + `save` | — |

### Front end (`web/`)

- Layout copied in spirit from the reference: top bar `#2b4b6b` with title "智慧教学管理系统 — 教师/学生/管理员",
  user name and 退出 button; collapsible sidebar (`el-menu`, dark); breadcrumb; white card content area;
  `el-table` with border/stripe, `el-pagination` (5/10/20 per page), search input with field selector,
  edit (blue) / delete (red) icon buttons, `el-dialog` forms with validation.
- A small `DsTag` component in each page header shows the `ds` string the API returned.
- Pages (route → content):
  - **Admin**: 首页概览 (ECharts: GPA histogram, course averages, attendance heatmap, teacher ratings), 学生管理
    (table + add/edit dialog + records drawer), 教师管理, 课程与学习计划 (ECharts graph of prerequisites,
    Gantt with slack, critical courses highlighted), 通知发布 (form, queued list, dispatch report with Huffman
    ratio), 综合查询 (mode tabs, results open the detail), 排序与性能 (key/algorithm/order pickers, result table,
    comparison/move/time stats; benchmark table), 总评公式 (infix input, postfix shown, error message), 数据管理.
  - **Teacher**: 首页 (my courses, queue lengths), 学生名单 (per course), 考勤录入 (students × sessions grid,
    click a cell to cycle 出勤/迟到/请假/缺勤; absentee list for one session), 作业 (assign; list), 作业批改
    (queue head card + grade form + list of what follows), 答疑 (queue head + answer box), 成绩录入 (editable
    usual/exam per student, 撤销 button with undo depth), 成绩统计 (course stats, ranking by chosen algorithm).
  - **Student**: 首页 (GPA, honours, warnings), 我的成绩 (per course usual/exam/hw/attend → total, grade point),
    我的考勤, 作业提交, 我要提问 (and my answered questions), 学生评教 (1–5 stars per teacher), 学习计划, 通知.
- `src/api.js` wraps `fetch`/axios with the token and shows `ElMessage.error` on `{ok:false}`.

### Run instructions (README "Web GUI" section)

```
cmake -S . -B build && cmake --build build
./build/smart_teaching --serve            # back end on :8088, data in ./data
cd web && npm install && npm run dev      # open http://localhost:5173
# or: cd web && npm run build, then only ./build/smart_teaching --serve → http://localhost:8088
```
Accounts: `admin` / teacher id / student id, password `123456`.

## Testing

- `tests/test_main.cpp`: JSON escaping (Chinese, quotes, control chars), query-string decoding, request
  parsing from a raw string, the new core operations (`updateStudent` keeps the name index right,
  `removeRecord`, queue snapshots, course-scoped queue behaviour), role checks in the API layer called directly
  (no socket).
- A smoke script `scripts/smoke.sh` starts `--serve` on a free port and `curl`s login + a few routes per role.
- `./build/unit_tests` and `./build/smart_teaching --demo` must still pass/run (AGENTS.md rule 5), with
  `-Wall -Wextra` and no warnings.

## Decided: one grading queue and one Q&A queue per course

Today the grading queue and the Q&A queue are one queue each for the whole school, so "grade next" would
often hand a teacher another course's work. The team chose **one queue per course**:
`ds::SeqList<ds::CircularQueue<int>>` indexed by course position, same structure, still FIFO.

- `submitHomework` enqueues into the homework's course queue; `askQuestion` into the question's course queue.
- `nextToGrade(course)`, `gradeNext(course, grade, comment)`, `pendingGrading(course)`, and the same for
  questions. The no-argument `pendingGrading()` / `pendingQuestions()` stay as school-wide totals (sum over
  courses) so the CLI and `--demo` keep printing the same counts.
- The CLI menu and `--demo` pick a course first (demo uses course 2, 数据结构, as it does for the Q&A example).
- `Storage.cpp` rebuilds the per-course queues on load in file order, so FIFO order survives a restart.
- `README.md` and `docs/design.md`: the 循环队列 row says "one queue per course".
- Tests: submissions to two courses land in separate queues; FIFO within a course; grading one course never
  changes another's queue; reload keeps order.

(Rejected: keep one shared queue and block a teacher whose course is not at the front — faithful to the old
core but leaves teachers stuck in a demo.)

## Left to the builder

- Exact route names and JSON field names; component file layout; port fallback if 8088 is taken.
- Visual details within the reference's style; icons (`@element-plus/icons-vue`).
- Whether the notices page reads `outbox_app.txt` lines or keeps a dispatched-notice list in memory.
- How the overview charts are split into components.
