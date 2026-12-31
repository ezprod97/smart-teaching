<!-- Prerequisite graph and Gantt chart. ve / vl / critical path come from the C++ core. -->
<template>
  <PageCard title="先修关系与关键路径" :ds="ds">
    <template v-if="plan">
      <el-alert v-if="!plan.ok" type="error" :title="$t('先修关系存在回路, 无法排出学习计划')" :closable="false" />
      <template v-else>
        <p>{{ $t('完成全部课程最少需要') }} <b>{{ $t('{n} 周', { n: plan.length }) }}</b>{{ $t('。拓扑序:') }} {{ plan.order.map(nameOf).join(' → ') }}</p>
        <p class="muted">{{ $t('金色为关键路径:') }} {{ criticalPath }}</p>
        <EChart :option="graph" height="300px" />
        <h4>{{ $t('学习计划甘特图') }}</h4>
        <EChart :option="gantt" height="290px" />
        <el-table :data="plan.rows" border stripe>
          <el-table-column :label="$t('课程')" min-width="150"><template #default="{ row }">{{ $t(row.name) }}</template></el-table-column><el-table-column prop="weeks" :label="$t('周数')" />
          <el-table-column prop="ve" :label="$t('最早开课 ve')" /><el-table-column prop="vl" :label="$t('最迟开课 vl')" /><el-table-column prop="slack" :label="$t('机动时间')" />
          <el-table-column :label="$t('关键')"><template #default="{ row }"><el-tag v-if="row.critical" type="warning">{{ $t('关键课程') }}</el-tag></template></el-table-column>
        </el-table>
      </template>
    </template>
  </PageCard>
</template>
<script setup>
import { tr } from '../i18n'
import { computed, onMounted, ref } from 'vue'
import { get } from '../api'
import { C } from '../colors'
import EChart from './EChart.vue'

const plan = ref(null), courses = ref([]), ds = ref('')
const nameOf = (id) => tr(id < 0 ? '结束' : courses.value.find((c) => c.id === id)?.name ?? '?')
onMounted(async () => {
  const [p, c] = await Promise.all([get('/plan'), get('/courses')])
  courses.value = c.data; plan.value = p.data; ds.value = p.ds
})
const isCritical = (a, b) => plan.value.critical.some((e) => e.from === a && e.to === b)
const criticalPath = computed(() => plan.value.critical.map((e) => `${nameOf(e.from)} → ${nameOf(e.to)}`).join(', '))

const graph = computed(() => {
  const used = {}
  const nodes = plan.value.rows.map((r) => {      // x = earliest start week, courses starting together are stacked
    const k = (used[r.ve] = (used[r.ve] ?? -1) + 1)
    return { id: String(r.course), name: tr(r.name), x: r.ve * 20, y: k * 90, itemStyle: { color: r.critical ? C.accent : C.fern } }
  })
  nodes.push({ id: 'end', name: tr('结束'), x: plan.value.length * 20, y: 90, itemStyle: { color: C.muted } })
  const links = courses.value.flatMap((c) => c.prereq.map((p) => ({ source: String(p), target: String(c.id), hot: isCritical(p, c.id) })))
  courses.value.forEach((c) => links.push({ source: String(c.id), target: 'end', hot: isCritical(c.id, -1), faint: true }))
  return {
    tooltip: { formatter: (p) => (p.dataType === 'node' ? p.name : '') },
    series: [{
      type: 'graph', layout: 'none', left: 90, right: 90, top: 40, bottom: 40, symbolSize: 34, edgeSymbol: ['none', 'arrow'], edgeSymbolSize: 9,
      label: { show: true, position: 'bottom', color: C.text }, data: nodes,
      links: links.map((l) => ({ source: l.source, target: l.target, lineStyle: { color: l.hot ? C.accent : l.faint ? C.sand : C.muted, width: l.hot ? 3 : 1, curveness: 0.08 } }))
    }]
  }
})
const gantt = computed(() => {
  const rows = [...plan.value.rows].reverse()
  return {
    tooltip: { formatter: (p) => { const r = rows[p.dataIndex]; return `${tr(r.name)}<br>${tr('第 {a} ~ {b} 周', { a: r.ve + 1, b: r.ve + r.weeks })}<br>${tr('最多可推迟 {n} 周', { n: r.slack })}` } },
    legend: { data: [tr('上课'), tr('机动时间')], top: 0 },
    grid: { left: 10, right: 30, top: 34, bottom: 24, containLabel: true },
    xAxis: { type: 'value', name: tr('周'), max: plan.value.length }, yAxis: { type: 'category', data: rows.map((r) => tr(r.name)) },
    series: [
      { type: 'bar', stack: 'a', silent: true, itemStyle: { color: 'transparent' }, data: rows.map((r) => r.ve) },
      { name: tr('上课'), type: 'bar', stack: 'a', color: C.fern, data: rows.map((r) => ({ value: r.weeks, itemStyle: { color: r.critical ? C.accent : C.fern } })) },
      { name: tr('机动时间'), type: 'bar', stack: 'a', color: C.sand, data: rows.map((r) => r.slack) }
    ]
  }
})
</script>
