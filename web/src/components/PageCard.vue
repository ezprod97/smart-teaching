<template>
  <el-card shadow="never" class="card">
    <template #header>
      <div class="head"><component :is="iconFor(icon || title)" :size="20" class="icon" /><strong>{{ $t(title) }}</strong><DsTag :text="ds" /><span class="space" /><slot name="actions" /></div>
    </template>
    <slot />
  </el-card>
</template>
<script setup>
import { iconFor } from '../icons'
defineProps({ title: String, icon: String, ds: { type: String, default: '' } })
</script>
<style scoped>
.card { margin-bottom: 16px; }
.head { display: flex; flex-wrap: wrap; align-items: center; gap: 12px; min-height: 32px; }
.icon { color: var(--fern); }
.space { flex: 1; }
</style>
