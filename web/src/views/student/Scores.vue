<template>
  <PageCard v-if="d" :title="$t('我的成绩 — 绩点 {n}', { n: d.gpa.toFixed(2) })" icon="我的成绩" :ds="ds"><ScoreTable :items="d.items" /><EChart :option="chart" style="margin-top: 16px" /></PageCard>
</template>
<script setup>
import { tr } from '../../i18n'
import { computed, onMounted, ref } from 'vue'
import { get } from '../../api'
import { C } from '../../colors'
import EChart from '../../components/EChart.vue'
import ScoreTable from '../../components/ScoreTable.vue'
const d = ref(null), ds = ref('')
onMounted(async () => { const r = await get('/scores/mine'); d.value = r.data; ds.value = r.ds })
const chart = computed(() => ({ tooltip: {}, grid: { left: 10, right: 20, top: 30, bottom: 10, containLabel: true }, xAxis: { type: 'category', data: d.value.items.map((s) => tr(s.courseName)), axisLabel: { interval: 0, width: 110, overflow: 'break' } }, yAxis: { type: 'value', name: tr('总评'), max: 100 },
  series: [{ type: 'bar', barMaxWidth: 60, data: d.value.items.map((s) => ({ value: +s.total.toFixed(1), itemStyle: { color: s.total < 60 ? C.danger : C.fern } })), label: { show: true, position: 'top' } }] }))
</script>
