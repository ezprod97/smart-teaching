<!-- Shows which data structure answered the last request. -->
<template><el-tag v-if="text" type="success" size="small" class="ds" disable-transitions><Binary :size="13" class="b" /> {{ $t('数据结构') }}: {{ $t(text) }}</el-tag></template>
<script setup>
import { Binary } from '@lucide/vue'
defineProps({ text: { type: String, default: '' } })
</script>
<style scoped>.b { vertical-align: -2px; } .ds { font-weight: normal; max-width: 100%; height: auto; min-height: 20px; white-space: normal; line-height: 1.5; }</style>
