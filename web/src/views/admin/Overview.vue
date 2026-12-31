<template>
  <div v-if="d">
    <div class="stats">
      <StatCard label="学生数" :value="d.counts.students" /><StatCard label="教师数" :value="d.counts.teachers" /><StatCard label="课程数" :value="d.counts.courses" />
      <StatCard label="平均绩点" :value="d.avgGpa.toFixed(2)" /><StatCard label="待批改作业" :value="d.counts.pendingGrading" /><StatCard label="待回答问题" :value="d.counts.pendingQuestions" />
      <StatCard label="排队通知" :value="d.counts.queuedNotices" /><StatCard label="学完全部课程" :value="$t('{n} 周', { n: d.planLength })" />
    </div>
    <div class="two">
      <PageCard title="绩点分布"><EChart :option="gpa" /></PageCard>
      <PageCard title="各课程平均总评与及格率"><EChart :option="courses" /></PageCard>
      <PageCard title="缺勤热力图 (课程 × 课次)" :ds="ds"><EChart :option="heat" height="380px" /></PageCard>
      <PageCard title="教师授课评价"><EChart :option="teachers" height="380px" /></PageCard>
    </div>
  </div>
</template>
<script setup>
import { tr } from '../../i18n'
import { computed, onMounted, ref } from 'vue'
import { get } from '../../api'
import { C } from '../../colors'
import EChart from '../../components/EChart.vue'
import StatCard from '../../components/StatCard.vue'

const d = ref(null), ds = ref('')
onMounted(async () => { const r = await get('/overview'); d.value = r.data; ds.value = r.ds })
const grid = { left: 10, right: 50, top: 30, bottom: 10, containLabel: true }
const gpa = computed(() => ({
  tooltip: {}, grid, xAxis: { type: 'category', name: tr('绩点'), data: d.value.gpaHistogram.map((b) => `${b.from}–${b.to}`) }, yAxis: { type: 'value', name: tr('人数') },
  series: [{ type: 'bar', color: C.fern, data: d.value.gpaHistogram.map((b) => b.count), label: { show: true, position: 'top' } }]
}))
const courses = computed(() => {
  const c = [...d.value.courses].reverse()
  return {
    tooltip: { formatter: (p) => `${tr(c[p.dataIndex].name)}<br>${tr('平均总评')} ${c[p.dataIndex].avgTotal.toFixed(1)}` }, grid: { ...grid, right: 130 },
    xAxis: { type: 'value', max: 100 }, yAxis: { type: 'category', data: c.map((x) => tr(x.name)) },
    series: [{ type: 'bar', color: C.fern, data: c.map((x) => x.avgTotal), label: { show: true, position: 'right', formatter: (p) => `${p.value.toFixed(1)} · ${tr('及格')} ${(100 * c[p.dataIndex].passRate).toFixed(0)}%` } }]
  }
})
const heat = computed(() => {
  const a = d.value.attendance, codes = d.value.courses.map((c) => c.code), n = Math.max(...a.map((x) => x.session))
  return {
    tooltip: { formatter: (p) => { const x = a[p.dataIndex]; return `${x.code} ${tr('第 {n} 次课', { n: x.session })}<br>${tr('缺勤 {a} · 迟到 {b} · 请假 {c}', { a: x.absent, b: x.late, c: x.leave })}` } },
    grid: { left: 10, right: 10, top: 10, bottom: 70, containLabel: true },
    xAxis: { type: 'category', data: Array.from({ length: n }, (_, i) => i + 1) }, yAxis: { type: 'category', data: codes },
    visualMap: { min: 0, max: Math.max(1, ...a.map((x) => x.absent)), orient: 'horizontal', left: 'center', bottom: 0, text: [tr('缺勤多'), tr('少')], inRange: { color: [C.pale, C.sage, C.pine] } },
    series: [{ type: 'heatmap', data: a.map((x) => [x.session - 1, codes.indexOf(x.code), x.absent]), itemStyle: { borderColor: '#fff', borderWidth: 2 } }]
  }
})
const teachers = computed(() => {
  const t = [...d.value.teachers].reverse()
  return {
    tooltip: { formatter: (p) => `${t[p.dataIndex].name} (${t[p.dataIndex].code})<br>${t[p.dataIndex].rating.toFixed(2)} ${tr('星')}` }, grid,
    xAxis: { type: 'value', max: 5 }, yAxis: { type: 'category', data: t.map((x) => `${x.name} ${x.id}`), axisLabel: { fontSize: 11, interval: 0 } },
    series: [{ type: 'bar', color: C.fern, data: t.map((x) => x.rating), label: { show: true, position: 'right', formatter: (p) => p.value.toFixed(2) } }]
  }
})
</script>
