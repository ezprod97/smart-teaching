<template>
  <el-card shadow="never">
    <div class="stat"><span class="chip" :class="{ alert }"><component :is="iconFor(label)" :size="22" /></span>
      <div><div class="muted">{{ $t(label) }}</div><div class="value" :class="{ danger: alert }">{{ value }}</div></div></div>
  </el-card>
</template>
<script setup>
import { iconFor } from '../icons'
defineProps({ label: String, value: [String, Number], alert: Boolean })
</script>
<style scoped>
.stat { display: flex; align-items: center; gap: 14px; }
.chip { display: grid; place-items: center; width: 46px; height: 46px; border-radius: 12px; background: color-mix(in srgb, var(--sage) 35%, white); color: var(--hunter); flex: none; }
.chip.alert { background: var(--el-color-danger-light-9); color: var(--el-color-danger); }
.value { font-size: 24px; font-weight: 600; margin-top: 2px; }
</style>
