<template><div ref="box" :style="{ height, width: '100%' }" /></template>
<script setup>
import { onBeforeUnmount, onMounted, ref, watch } from 'vue'
import * as echarts from 'echarts'

const props = defineProps({ option: Object, height: { type: String, default: '300px' } })
const box = ref()
let chart, watcher
const draw = () => props.option && chart?.setOption(props.option, true)
onMounted(() => {
  chart = echarts.init(box.value)
  draw()
  watcher = new ResizeObserver(() => chart.resize())
  watcher.observe(box.value)
})
watch(() => props.option, draw)
onBeforeUnmount(() => { watcher?.disconnect(); chart?.dispose() })
</script>
