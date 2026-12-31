<template>
  <PageCard title="成绩统计">
    <div class="toolbar"><CoursePicker v-model="course" /></div>
    <template v-if="scores.length"><div class="stats"><StatCard label="人数" :value="scores.length" /><StatCard label="平均总评" :value="avg.toFixed(1)" /><StatCard label="及格率" :value="(100 * pass).toFixed(1) + '%'" /></div><EChart :option="chart" height="260px" /></template>
  </PageCard>
  <PageCard title="成绩排名" :ds="ds">
    <div class="toolbar"><SortControls v-model:algo="algo" v-model:desc="desc" /></div>
    <template v-if="r"><p>{{ $t(r.algoName) }}: {{ $t('比较 {a} 次 · 移动 {b} 次', { a: r.comparisons, b: r.moves }) }} · {{ r.ms.toFixed(3) }} ms</p>
      <el-table :data="r.items.slice((page - 1) * 10, page * 10)" border stripe><el-table-column type="index" :label="$t('名次')" width="65" :index="(i) => (page - 1) * 10 + i + 1" /><el-table-column prop="id" :label="$t('学号')" width="110" /><el-table-column prop="name" :label="$t('姓名')" min-width="110" /><el-table-column prop="class" :label="$t('班级')" width="120" /><el-table-column :label="$t('总评')" width="90"><template #default="{ row }">{{ row.value.toFixed(1) }}</template></el-table-column></el-table>
      <el-pagination v-model:current-page="page" class="pager" :total="r.items.length" :page-size="10" layout="total, prev, pager, next" /></template>
  </PageCard>
</template>
<script setup>
import { tr } from '../../i18n'
import { computed, ref, watch } from 'vue'
import { get, latest } from '../../api'
import { C } from '../../colors'
import CoursePicker from '../../components/CoursePicker.vue'
import EChart from '../../components/EChart.vue'
import SortControls from '../../components/SortControls.vue'
import StatCard from '../../components/StatCard.vue'
const fetchOrder = latest(get), fetchScores = latest(get)
const course = ref(null), scores = ref([]), algo = ref('quick'), desc = ref(true), r = ref(null), ds = ref(''), page = ref(1)
const avg = computed(() => scores.value.reduce((a, s) => a + s.total, 0) / scores.value.length)
const pass = computed(() => scores.value.filter((s) => s.total >= 60).length / scores.value.length)
const chart = computed(() => {      // buckets are only for the picture, every total comes from C++
  const n = Array(10).fill(0); scores.value.forEach((s) => n[Math.min(9, Math.max(0, Math.floor(s.total / 10)))]++)
  return { tooltip: {}, grid: { left: 10, right: 40, top: 30, bottom: 10, containLabel: true }, xAxis: { type: 'category', name: tr('总评'), data: n.map((_, i) => `${i * 10}–${i * 10 + 10}`) }, yAxis: { type: 'value', name: tr('人数') }, series: [{ type: 'bar', data: n, color: C.fern, label: { show: true, position: 'top' } }] }
})
async function rank() { const x = await fetchOrder('/sort', { target: 'students', key: 'course', course: course.value, algo: algo.value, desc: desc.value ? 1 : 0 }); r.value = x.data; ds.value = x.ds; page.value = 1 }
watch(course, async () => { rank(); scores.value = (await fetchScores('/scores', { course: course.value })).data.items })
watch([algo, desc], rank)
</script>
