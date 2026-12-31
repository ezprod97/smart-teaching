<template>
  <el-table :data="items" border stripe>
    <el-table-column :label="$t('课程')" min-width="150"><template #default="{ row }">{{ $t(row.courseName) }}</template></el-table-column>
    <el-table-column prop="teacherName" :label="$t('教师')" min-width="110" />
    <el-table-column v-for="c in cols" :key="c[0]" :label="$t(c[1])" width="115"><template #default="{ row }">{{ row[c[0]].toFixed(1) }}</template></el-table-column>
    <el-table-column :label="$t('总评')" width="80"><template #default="{ row }"><b :class="{ danger: row.total < 60 }">{{ row.total.toFixed(1) }}</b></template></el-table-column>
    <el-table-column :label="$t('绩点')" width="80"><template #default="{ row }">{{ row.gradePoint.toFixed(1) }}</template></el-table-column>
  </el-table>
</template>
<script setup>
defineProps({ items: Array })
const cols = [['usual', '平时'], ['exam', '期末'], ['hw', '作业'], ['attend', '出勤']]
</script>
