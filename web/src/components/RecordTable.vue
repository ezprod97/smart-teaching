<template>
  <el-table :data="items" border stripe :empty-text="$t('没有记录')">
    <el-table-column :label="$t('类型')" width="100"><template #default="{ row }"><el-tag :type="row.type === 3 ? 'danger' : 'success'">{{ $t(row.typeName) }}</el-tag></template></el-table-column>
    <el-table-column prop="title" :label="$t('名称')" min-width="160" /><el-table-column prop="date" :label="$t('日期')" width="120" /><el-table-column prop="level" :label="$t('等级')" width="70" />
    <slot />
  </el-table>
</template>
<script setup>defineProps({ items: Array })</script>
