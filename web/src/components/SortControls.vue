<!-- Algorithm and direction pickers, shared by the admin and teacher ranking pages. -->
<template>
  <el-select :model-value="algo" style="width: 150px" :aria-label="$t('排序算法')" @change="$emit('update:algo', $event)"><el-option v-for="(n, k) in ALGOS" :key="k" :label="$t(n)" :value="k" /></el-select>
  <el-switch :model-value="desc" :active-text="$t('降序')" :inactive-text="$t('升序')" @change="$emit('update:desc', $event)" />
</template>
<script setup>
defineProps({ algo: String, desc: Boolean })
defineEmits(['update:algo', 'update:desc'])
const ALGOS = { insertion: '直接插入', shell: '希尔', bubble: '冒泡', quick: '快速', selection: '简单选择', heap: '堆' }
</script>
