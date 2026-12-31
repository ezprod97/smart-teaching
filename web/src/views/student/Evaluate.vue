<template>
  <PageCard title="学生评教"><el-table :data="items" border stripe>
    <el-table-column :label="$t('课程')" min-width="150"><template #default="{ row }">{{ $t(row.courseName) }}</template></el-table-column><el-table-column prop="name" :label="$t('教师')" min-width="110" /><el-table-column :label="$t('当前评分')" width="150"><template #default="{ row }">{{ $t('{x} ({n} 份)', { x: row.rating.toFixed(2), n: row.votes }) }}</template></el-table-column>
    <el-table-column :label="$t('我的评分')" width="170"><template #default="{ row }"><el-rate v-model="row.stars" :disabled="row.done" /></template></el-table-column>
    <el-table-column :label="$t('操作')" width="100"><template #default="{ row }"><el-button type="primary" size="small" :disabled="!row.stars || row.done" @click="send(row)">{{ $t(row.done ? '已提交' : '提交') }}</el-button></template></el-table-column>
  </el-table></PageCard>
</template>
<script setup>
import { onMounted, ref } from 'vue'
import { get, post } from '../../api'
const items = ref([])
onMounted(async () => {
  const mine = (await get('/scores/mine')).data.items
  items.value = await Promise.all(mine.map(async (s) => ({ ...(await get('/teachers/' + s.tid)).data, courseName: s.courseName, stars: 0, done: false })))
})
async function send(row) { row.done = true; try { Object.assign(row, (await post(`/teachers/${row.id}/evaluate`, { stars: row.stars })).data) } catch { row.done = false } }
</script>
