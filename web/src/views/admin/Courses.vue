<template>
  <PageCard title="课程" :ds="ds">
    <el-table :data="items" border stripe>
      <el-table-column prop="code" :label="$t('代码')" width="90" /><el-table-column :label="$t('课程')" min-width="150"><template #default="{ row }">{{ $t(row.name) }}</template></el-table-column><el-table-column prop="credit" :label="$t('学分')" width="90" /><el-table-column prop="weeks" :label="$t('周数')" width="90" />
      <el-table-column :label="$t('先修')" min-width="170"><template #default="{ row }">{{ row.prereq.map((p) => $t(items.find((c) => c.id === p)?.name)).join(', ') || '—' }}</template></el-table-column>
      <el-table-column :label="$t('任课教师')" min-width="230"><template #default="{ row }">{{ row.teachers.map((t) => t.name).join(', ') }}</template></el-table-column><el-table-column prop="students" :label="$t('人数')" width="90" />
    </el-table>
  </PageCard>
  <PlanChart />
</template>
<script setup>
import { onMounted, ref } from 'vue'
import { get } from '../../api'
import PlanChart from '../../components/PlanChart.vue'
const items = ref([]), ds = ref('')
onMounted(async () => { const r = await get('/courses'); items.value = r.data; ds.value = r.ds })
</script>
