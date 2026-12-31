// English for every interface text. Keys are the Chinese texts used in the pages and sent by the server.
export const EN = {
  // general
  智慧教学管理系统: 'Smart Teaching Management System', 管理员: 'Admin', 教师: 'Teacher', 学生: 'Student', 退出: 'Log out', 首页: 'Home', 展开菜单: 'Expand menu', 收起菜单: 'Collapse menu',
  保存: 'Save', 取消: 'Cancel', 重置: 'Reset', 查询: 'Search', 刷新: 'Refresh', 提交: 'Submit', 发送: 'Send', 操作: 'Actions', 详情: 'Details', 编辑: 'Edit', 编号: 'ID', 名称: 'Name', 类型: 'Type', 状态: 'Status',
  已保存: 'Saved', 已提交: 'Submitted', 数据结构: 'Data structure', 结束: 'End', 周: 'weeks', 人数: 'Students', '{n} 周': '{n} weeks',
  // login
  登录: 'Log in', 账号: 'Account', 密码: 'Password', '默认密码 123456': 'Default password 123456', '账号 admin': 'Account: admin', '工号, 例如 T007': 'Staff ID, e.g. T007', '学号, 例如 25120008': 'Student ID, e.g. 25120008', 请输入账号和密码: 'Enter your account and password',
  // menus and card titles
  首页概览: 'Overview', 学生管理: 'Students', 教师管理: 'Teachers', 课程与学习计划: 'Courses & Plan', 通知发布: 'Notices', 综合查询: 'Search', 排序与性能: 'Sorting', 总评公式: 'Grade Formula', 数据管理: 'Data',
  学生名单: 'Class List', 考勤录入: 'Attendance', 作业布置: 'Homework', 作业批改: 'Grading', 答疑: 'Q&A', 成绩录入: 'Scores', 成绩统计: 'Statistics',
  我的成绩: 'My Scores', 我的考勤: 'My Attendance', 作业提交: 'Homework', 我要提问: 'Ask a Question', 学生评教: 'Rate Teachers', 学习计划: 'Study Plan', 通知: 'Notices',
  绩点分布: 'GPA distribution', 各课程平均总评与及格率: 'Average total and pass rate by course', '缺勤热力图 (课程 × 课次)': 'Absences (course × session)', 教师授课评价: 'Teacher ratings', 先修关系与关键路径: 'Prerequisites and critical path',
  发布通知: 'New notice', 排序: 'Sorting', 性能测试: 'Benchmark', 某次课缺勤名单: 'Absentees of one session', 布置作业: 'Assign homework', 作业列表: 'Homework list', 后续队列: 'Next in queue', 后续问题: 'Next questions', 成绩排名: 'Ranking',
  我的信息: 'My details', 我的课程: 'My courses', 获奖与记录: 'Awards and records', 我的问题: 'My questions', '我的成绩 — 绩点 {n}': 'My Scores — GPA {n}', '欢迎, {name}': 'Welcome, {name}',
  // figures and columns
  学生数: 'Students', 教师数: 'Teachers', 课程数: 'Courses',   平均绩点: 'Average GPA', 待批改作业: 'To grade', 待回答问题: 'To answer', 排队通知: 'Queued notices', 学完全部课程: 'Time to finish all', 绩点: 'GPA', 荣誉分: 'Honours', 不良记录: 'Violations', 选课数: 'Courses', 平均总评: 'Average total', 及格率: 'Pass rate', 及格: 'pass',
  学号: 'Student ID', 姓名: 'Name', 专业: 'Major', 班级: 'Class', 电话: 'Phone', 邮箱: 'Email', 工号: 'Staff ID', 职称: 'Title', 课程: 'Course', 评分: 'Rating', 评价人数: 'Votes', 星: 'stars',
  代码: 'Code', 学分: 'Credits', 周数: 'Weeks', 先修: 'Prerequisites', 任课教师: 'Teachers', '最早开课 ve': 'Earliest start (ve)', '最迟开课 vl': 'Latest start (vl)', 机动时间: 'Slack', 关键: 'Critical', 关键课程: 'Critical', 上课: 'Teaching',
  平时: 'Coursework', 期末: 'Final exam', 作业: 'Homework', 出勤: 'Attendance', 总评: 'Total', '荣誉分 / 不良记录': 'Honours / violations',
  // study plan
  学习计划甘特图: 'Study plan (Gantt chart)', '先修关系存在回路, 无法排出学习计划': 'The prerequisites contain a cycle, so no plan is possible', 完成全部课程最少需要: 'All courses take at least', '。拓扑序:': '. Topological order:', '金色为关键路径:': 'Gold marks the critical path:',
  '第 {a} ~ {b} 周': 'Weeks {a}–{b}', '最多可推迟 {n} 周': 'Can start up to {n} weeks later',
  '缺勤 {a} · 迟到 {b} · 请假 {c}': 'Absent {a} · late {b} · excused {c}', '第 {n} 次课': 'Session {n}', 缺勤多: 'More absences', 少: 'Fewer',
  // students and records
  请输入关键词: 'Enter a keyword', 添加学生: 'Add student', 编辑学生: 'Edit student', 学生详情: 'Student details', '新学生会自动选修全部课程 (每门课的第一位教师)。': 'New students are enrolled in every course (with its first teacher).',
  请输入学号: 'Enter a student ID', 只能包含字母和数字: 'Letters and digits only', 请输入姓名: 'Enter a name', '工号 (T005) 或姓名': 'Staff ID (T005) or name', 按姓名查找: 'Search by name',
  课程成绩: 'Course scores', '获奖 / 竞赛 / 学术交流 / 不良记录': 'Awards / competitions / exchanges / violations', 获奖: 'Award', 竞赛: 'Competition', 学术交流: 'Exchange', 日期: 'Date', 等级: 'Level', 级别: 'Level', 严重程度: 'Severity', 没有记录: 'No records',
  添加记录: 'Add record', 删除记录: 'Delete record', '有 {n} 条名称为“{title}”的记录, 将全部删除。': '{n} records are named “{title}”. All of them will be deleted.', '删除记录“{title}”?': 'Delete the record “{title}”?',
  // notices
  标题: 'Title', 内容: 'Content', 优先级: 'Priority', 普通: 'Normal', 重要: 'Important', 紧急: 'Urgent', 渠道: 'Channels', 短信: 'SMS', 邮件: 'Email', 对象: 'Send to', 全体: 'Everyone', 全体教师: 'All teachers', 全体学生: 'All students', 某课程: 'One course', 选择课程: 'Choose a course',
  加入队列: 'Add to queue', 已加入队列: 'Added to the queue', 排队中: 'Waiting:', '条。紧急通知先发送, 同一优先级先进先出。': 'notices. Urgent ones go first; equal priority is first in, first out.', 全部发送: 'Send all',
  '模拟发送: 结果写入 data/outbox_*.txt; 选择 App 渠道的通知会显示在教师和学生的页面上。': 'Sending is simulated: results go to data/outbox_*.txt. Notices sent by App also appear on the teacher and student pages.', 发送报告: 'Dispatch report', 短信哈夫曼压缩: 'SMS Huffman compression', 暂无通知: 'No notices',
  // search and sorting
  模糊查找: 'Fuzzy', 学号精确: 'Student ID', 姓名精确: 'Exact name', 工号精确: 'Staff ID ', '姓名 / 学号 / 专业 / 班级 / 教师 / 课程, 允许错字': 'Name / ID / major / class / teacher / course (typos allowed)', '例如 25120008': 'e.g. 25120008', '例如 张伟': 'e.g. 张伟', '例如 T005': 'e.g. T005',
  没有找到: 'Nothing found', 匹配字段: 'Matched field', 编辑距离: 'Edit distance', 排序算法: 'Sorting algorithm', 关键字: 'Sort key', 降序: 'Descending', 升序: 'Ascending', 直接插入: 'Insertion', 希尔: 'Shell', 冒泡: 'Bubble', 快速: 'Quick', 简单选择: 'Selection', 堆: 'Heap',
  不良记录严重程度: 'Violation severity', 课程总评: 'Course total', 授课评价: 'Rating', 任课数: 'Courses taught', 名次: 'Rank', 稳定: 'stable', 不稳定: 'not stable', '比较 {a} 次 · 移动 {b} 次': '{a} comparisons · {b} moves',
  运行性能测试: 'Run benchmark', '比较 6 种排序算法在 80 / 1000 / 5000 个随机数上的比较次数、移动次数和时间。': 'Compares the comparisons, moves and time of 6 sorting algorithms on 80 / 1000 / 5000 random numbers.', 随机输入: 'Random input', '已排序输入 (快速排序的最坏情况)': 'Already sorted input (worst case for quick sort)', 算法: 'Algorithm', 比较: 'Comparisons', 移动: 'Moves', 毫秒: 'ms',
  // formula and data
  中缀表达式: 'Infix', 后缀表达式: 'Postfix', 修改公式: 'Change the formula', 公式: 'Formula', '变量: usual 平时, exam 期末, hw 作业, attend 出勤 (都是 0~100)。可用 + - * / 和括号。保存后全部总评和绩点立即重新计算。': 'Variables: usual (coursework), exam (final exam), hw (homework), attend (attendance), all 0–100. Use + - * / and brackets. Saving recalculates every total and GPA at once.',
  '每次修改都会自动保存到 data/ 中的 CSV 文件, 这里可以手动再保存一次。': 'Every change is saved to the CSV files in data/ automatically. You can also save by hand here.', 重置示例数据: 'Reset sample data', '重新生成 6 门课程、18 位教师和指定人数的学生。': 'Generates 6 courses, 18 teachers and the chosen number of students again. ', 现有的全部修改都会丢失: 'All your changes will be lost', ', 其他用户需要重新登录。': ', and other users must log in again.', 学生人数: 'Number of students',
  '全部成绩、作业、考勤和记录的修改都会丢失, 无法恢复。确定重置?': 'All changes to scores, homework, attendance and records will be lost for good. Reset anyway?', '已生成 {n} 名学生': 'Generated {n} students',
  // teacher
  '点击格子切换: 出勤 → 迟到 → 请假 → 缺勤': 'Click a cell to switch: P present → L late → E excused → A absent', 出勤率: 'Attendance', 课次: 'Session', 第: 'Session', '次课, 缺勤 {n} 人': ': {n} absent', 迟到: 'Late', 到课: 'Present', 请假: 'Excused', 缺勤: 'Absent', 出: 'P', 迟: 'L', 假: 'E', 缺: 'A',
  截止日期: 'Due date', 布置: 'Assign', 已布置: 'Homework assigned', 布置教师: 'Assigned by', 已批改: 'Graded', 待批改: 'To grade', '份 (先交先批)': '(first in, first graded)', 没有待批改的作业: 'Nothing to grade', 分数: 'Score', 评语: 'Comment', 批改: 'Grade', 位置: 'Position', '仅显示接下来的 10 份, 共 {n} 份。': 'Showing the next 10 of {n}.', 请输入分数: 'Enter a score',
  待回答: 'To answer', '个 (先问先答)': '(first asked, first answered)', 没有待回答的问题: 'No questions waiting', 问题: 'Question', 请输入回答: 'Enter your answer', 回答: 'Answer', '撤销 ({n})': 'Undo ({n})', '修改后自动保存。作业和出勤由系统计算。': 'Changes are saved automatically. Homework and attendance are calculated by the system.',
  // student
  '迟到 / 请假 / 缺勤': 'Late / excused / absent', 全勤: 'Full attendance', '出勤率: 缺勤计 1 次, 迟到计 0.5 次, 请假不扣。': 'Attendance: an absence counts 1, a late arrival 0.5, excused absences are not counted.', 未提交: 'Not submitted', 请输入作业内容: 'Enter your homework', '每次作业只能提交一次。': 'Each homework can be submitted once only.', '已提交, 前面还有 {n} 份待批改': 'Submitted. {n} waiting ahead of yours',
  请输入问题: 'Enter your question', 提问: 'Ask', 还没有提问: 'No questions yet', '答 ({tid}):': 'Answer ({tid}):', 等待回答: 'Waiting for an answer', '已提交, 排在第 {n} 位': 'Submitted. You are number {n} in the queue', 当前评分: 'Current rating', 我的评分: 'My rating', '{x} ({n} 份)': '{x} ({n} votes)',
  // sample data
  程序设计基础: 'Programming Basics', 高等数学: 'Advanced Mathematics', 数据结构与算法基础: 'Data Structures & Algorithms', 电路原理: 'Circuit Theory', 大学英语: 'College English', 信号与系统: 'Signals & Systems', 通信工程: 'Communication Engineering', 电子信息工程: 'Electronic Information Engineering', 计算机科学与技术: 'Computer Science', 教授: 'Professor', 副教授: 'Associate Prof.', 讲师: 'Lecturer',
  // messages
  返回格式错误: 'Unexpected reply from the server', '登录已失效, 请重新登录': 'Your session has expired. Please log in again', '无法连接服务器, 请确认 smart_teaching --serve 正在运行': 'Cannot reach the server. Check that smart_teaching --serve is running', 账号或密码错误: 'Wrong account or password', 请先登录: 'Please log in', 没有权限: 'You do not have permission', 没有这个地址: 'No such address', 请求格式错误: 'The request is malformed', 参数错误: 'Invalid parameter',
  请选择课程: 'Choose a course', 没有这门课程: 'No such course', 不是你任教的课程: 'You do not teach this course', 你没有选这门课: 'You are not enrolled in this course', 找不到这名学生: 'Student not found', 找不到这位教师: 'Teacher not found', '成绩必须是 0~100 之间的数': 'Scores must be numbers from 0 to 100', 内容不能为空: 'Please fill in all the fields', '日期格式应为 YYYY-MM-DD': 'Dates must look like YYYY-MM-DD',
  只能查看自己的信息: 'You can only see your own details', 不是你课程的学生: 'This student is not in your courses', 学号只能包含字母和数字: 'Student IDs may contain only letters and digits', 学号为空或已存在: 'The student ID is empty or already taken', 请选择记录类型: 'Choose a record type', '等级必须是 1~5': 'The level must be 1 to 5', 教师只能对自己课程的成绩排序: 'Teachers can only rank their own courses',
  '公式错误: 只能使用数字、变量、+ - * / 和括号': 'Formula error: use only numbers, variables, + - * / and brackets', '公式错误: 缺少运算数、运算符或括号': 'Formula error: an operand, operator or bracket is missing', 请选择优先级: 'Choose a priority', 请至少选择一个发送渠道: 'Choose at least one channel', 请选择发送对象: 'Choose who to send it to', 没有待发送的通知: 'No notices to send', '学生人数必须是 70~1000': 'The number of students must be 70 to 1000',
  该学生没有选这门课: 'This student is not enrolled in the course', 课次超出范围: 'No such session', 考勤状态错误: 'Invalid attendance status', 没有这次作业: 'No such homework', 这次作业已经提交过了: 'You have already submitted this homework', '队首作业已变化, 请刷新后再批改': 'The first submission has changed. Refresh before grading', '队首问题已变化, 请刷新后再回答': 'The first question has changed. Refresh before answering',
  没有可撤销的修改: 'Nothing to undo', 撤销栈顶是其他课程的修改: 'The latest change belongs to another course', 只能评价自己课程的教师: 'You can only rate your own teachers', '评分必须是 1~5 星': 'Ratings must be 1 to 5 stars'
}

// For texts with changing parts, mostly the data-structure tags. Applied in order when EN has no entry.
export const PATTERNS = [
  [/^(.+) 第(\d+)次作业$/, (m, course, n) => `${EN[course] ?? course} – Homework ${n}`],
  [/^公式错误: 未知变量 (.+) \(可用/, 'Formula error: unknown variable $1 (use'],
  [/^请求无效: /, 'Invalid request: '],
  [/^(姓名|学号|专业|班级|教师|工号|课程|课程号): (.+)$/, (m, f, v) => `${f === '课程号' ? 'Course code' : EN[f]}: ${EN[v] ?? v}`],
  [/[\u4e00-\u9fff]+ (insertion|shell|bubble|quick|selection|heap)/, '$1 sort'],
  [/比较 (\d+) 次/, '$1 comparisons'], [/移动 (\d+) 次/, '$1 moves'], [/撤销深度 (\d+)/, 'undo depth $1'], [/队长 (\d+)/, 'length $1'], [/非零元/, 'nonzeros'],
  [/AVL 树插入/, 'AVL tree insert'], [/哈希表插入/, 'hash table insert'], [/哈希表更新/, 'Hash table update'], [/AVL 树/, 'AVL tree'], [/哈希表/, 'Hash table'], [/链地址法/, 'chaining'], [/顺序表遍历/, 'Sequential list scan'], [/顺序表 尾插/, 'Sequential list append'], [/顺序表/, 'Sequential list'],
  [/单链表 尾插/, 'Linked list append'], [/单链表 删除/, 'Linked list delete'], [/折半查找/, 'Binary search'], [/编辑距离 \(动态规划\)/, 'Edit distance (dynamic programming)'],
  [/稀疏矩阵三元组/, 'Sparse matrix triples'], [/稀疏矩阵 插入\/删除三元组/, 'Sparse matrix: insert/delete triple'], [/稀疏矩阵 按行 rpos/, 'Sparse matrix by row (rpos)'], [/稀疏矩阵/, 'Sparse matrix'], [/快速转置/, 'Fast transpose'],
  [/邻接表/, 'Adjacency list'], [/拓扑排序\(栈\)/, 'topological sort (stack)'], [/关键路径/, 'critical path'], [/循环队列 入队/, 'Circular queue: enqueue'], [/循环队列/, 'Circular queue'], [/链栈/, 'Linked stack'], [/栈: 中缀→后缀, 双栈求值/, 'Stack: infix → postfix, two-stack evaluation'],
  [/优先队列出队/, 'Priority queue dequeue'], [/哈夫曼编码/, 'Huffman coding'], [/优先队列 \(堆\)/, 'Priority queue (heap)'], [/6 种排序/, '6 sorting algorithms']
]
