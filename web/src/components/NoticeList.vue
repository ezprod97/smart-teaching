<template>
  <el-empty v-if="!items.length" :description="$t('暂无通知')" :image-size="70" />
  <div v-for="(n, i) in items" v-else :key="i" class="line">
    <el-tag :type="{ 紧急: 'danger', 重要: 'warning' }[n.priority] || 'info'">{{ $t(n.priority) }}</el-tag><span class="pre">{{ n.text }}</span>
  </div>
</template>
<script setup>
import { onMounted, ref } from 'vue'
import { get } from '../api'
const items = ref([])
onMounted(async () => { items.value = (await get('/notices/mine')).data })
</script>
<style scoped>.line { display: flex; gap: 12px; align-items: flex-start; padding: 10px 0; border-bottom: 1px solid var(--line); }</style>
