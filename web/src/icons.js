// Lucide icons for stat cards and page cards, looked up by their title.
import { Activity, Archive, Award, Bell, BellRing, BookOpen, CalendarCheck, CalendarClock, CalendarRange, CalendarX2, ChartColumn, ChartNoAxesColumn, CircleHelp, ClipboardList, Database, FileCheck2, FilePenLine, FilePlus2, Gauge, GraduationCap, Grid3x3, IdCard, Library, ListOrdered, ListTodo, Megaphone, MessageCircleQuestionMark, MessagesSquare, Network, PenLine, Percent, Presentation, Search, Send, Sigma, Star, Target, TriangleAlert, Trophy, Users } from '@lucide/vue'

const ICONS = {
  学生数: GraduationCap, 教师数: Presentation, 课程数: BookOpen, 教师: Presentation, 课程: BookOpen, 平均绩点: Gauge, 待批改作业: FilePenLine, 待回答问题: MessageCircleQuestionMark, 排队通知: BellRing, 学完全部课程: CalendarRange,
  绩点: Gauge, 荣誉分: Trophy, 不良记录: TriangleAlert, 选课数: Library, 人数: Users, 平均总评: Target, 及格率: Percent,
  绩点分布: ChartColumn, 各课程平均总评与及格率: ChartNoAxesColumn, '缺勤热力图 (课程 × 课次)': Grid3x3, 教师授课评价: Star, 学生管理: GraduationCap, 教师管理: Presentation,
  先修关系与关键路径: Network, 发布通知: Megaphone, 发送: Send, 综合查询: Search, 排序: ListOrdered, 性能测试: Activity, 总评公式: Sigma, 数据管理: Database, 通知: Bell,
  学生名单: Users, 考勤录入: CalendarCheck, 某次课缺勤名单: CalendarX2, 布置作业: FilePlus2, 作业列表: ClipboardList, 作业批改: FilePenLine, 后续队列: ListTodo, 答疑: MessagesSquare, 后续问题: ListTodo,
  成绩录入: PenLine, 成绩统计: ChartColumn, 成绩排名: Trophy, 我的成绩: ChartColumn, 我的信息: IdCard, 我的课程: Library, 获奖与记录: Award, 我的考勤: CalendarClock, 作业提交: FileCheck2, 我要提问: CircleHelp, 我的问题: MessagesSquare, 学生评教: Star
}
export const iconFor = (title = '') => ICONS[title] || Archive
