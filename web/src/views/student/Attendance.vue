<template>
  <PageCard title="我的考勤" :ds="ds">
    <el-table :data="items" border stripe>
      <el-table-column :label="$t('课程')" min-width="150"><template #default="{ row }">{{ $t(row.courseName) }}</template></el-table-column>
      <el-table-column :label="$t('出勤率')" min-width="200"><template #default="{ row }"><el-progress :percentage="+(100 * row.rate).toFixed(1)" :status="row.rate < 0.8 ? 'exception' : ''" /></template></el-table-column>
      <el-table-column :label="$t('迟到 / 请假 / 缺勤')" min-width="280"><template #default="{ row }"><span v-if="!row.entries.length" class="muted">{{ $t('全勤') }}</span><el-tag v-for="e in row.entries" :key="e.session" :type="['', 'warning', 'info', 'danger'][e.status]" style="margin: 2px 6px 2px 0">{{ $t('第 {n} 次课', { n: e.session }) }} {{ $t(['', '迟到', '请假', '缺勤'][e.status]) }}</el-tag></template></el-table-column>
    </el-table><p class="muted">{{ $t('出勤率: 缺勤计 1 次, 迟到计 0.5 次, 请假不扣。') }}</p>
  </PageCard>
</template>
<script setup>
import { onMounted, ref } from 'vue'
import { get } from '../../api'
const items = ref([]), ds = ref('')
onMounted(async () => { const r = await get('/attendance/mine'); items.value = r.data; ds.value = r.ds })
</script>
