import { ArrowDownWideNarrow, Bell, CalendarCheck, ChartColumn, ClipboardList, Database, FilePenLine, GraduationCap, House, LayoutDashboard, MessagesSquare, Network, PenLine, Presentation, Route, Search, Sigma, Star } from '@lucide/vue'

// path = last part of the route; view = file in views/<role>/
export const MENUS = {
  admin: [
    { title: '首页概览', icon: LayoutDashboard, path: 'overview', view: 'Overview' },
    { title: '学生管理', icon: GraduationCap, path: 'students', view: 'Students' },
    { title: '教师管理', icon: Presentation, path: 'teachers', view: 'Teachers' },
    { title: '课程与学习计划', icon: Network, path: 'courses', view: 'Courses' },
    { title: '通知发布', icon: Bell, path: 'notices', view: 'Notices' },
    { title: '综合查询', icon: Search, path: 'search', view: 'Search' },
    { title: '排序与性能', icon: ArrowDownWideNarrow, path: 'sort', view: 'Sort' },
    { title: '总评公式', icon: Sigma, path: 'formula', view: 'Formula' },
    { title: '数据管理', icon: Database, path: 'data', view: 'Data' }
  ],
  teacher: [
    { title: '首页', icon: House, path: 'home', view: 'Home' },
    { title: '学生名单', icon: GraduationCap, path: 'students', view: 'Students' },
    { title: '考勤录入', icon: CalendarCheck, path: 'attendance', view: 'Attendance' },
    { title: '作业布置', icon: ClipboardList, path: 'homework', view: 'Homework' },
    { title: '作业批改', icon: FilePenLine, path: 'grading', view: 'Grading' },
    { title: '答疑', icon: MessagesSquare, path: 'questions', view: 'Questions' },
    { title: '成绩录入', icon: PenLine, path: 'scores', view: 'Scores' },
    { title: '成绩统计', icon: ChartColumn, path: 'stats', view: 'Stats' }
  ],
  student: [
    { title: '首页', icon: House, path: 'home', view: 'Home' },
    { title: '我的成绩', icon: ChartColumn, path: 'scores', view: 'Scores' },
    { title: '我的考勤', icon: CalendarCheck, path: 'attendance', view: 'Attendance' },
    { title: '作业提交', icon: ClipboardList, path: 'homework', view: 'Homework' },
    { title: '我要提问', icon: MessagesSquare, path: 'questions', view: 'Questions' },
    { title: '学生评教', icon: Star, path: 'evaluate', view: 'Evaluate' },
    { title: '学习计划', icon: Route, path: 'plan', view: 'Plan' },
    { title: '通知', icon: Bell, path: 'notices', view: 'Notices' }
  ]
}
export const homeOf = (role) => (MENUS[role] ? `/${role}/${MENUS[role][0].path}` : '/login')
