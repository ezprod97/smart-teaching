<template>
  <PageCard title="教师管理" :ds="ds">
    <div class="toolbar"><el-input v-model.trim="q" :placeholder="$t('工号 (T005) 或姓名')" clearable style="width: 320px" @keyup.enter="load" @clear="load"><template #append><el-button :icon="Search" :aria-label="$t('查询')" @click="load" /></template></el-input></div>
    <el-table :data="items" border stripe>
      <el-table-column prop="id" :label="$t('工号')" width="90" /><el-table-column prop="name" :label="$t('姓名')" min-width="110" /><el-table-column :label="$t('职称')" width="125"><template #default="{ row }">{{ $t(row.title) }}</template></el-table-column>
      <el-table-column :label="$t('课程')" min-width="170"><template #default="{ row }">{{ row.courses.map((c) => $t(c.name)).join(', ') }}</template></el-table-column>
      <el-table-column prop="phone" :label="$t('电话')" width="130" /><el-table-column prop="email" :label="$t('邮箱')" min-width="160" />
      <el-table-column :label="$t('评分')" width="90"><template #default="{ row }">{{ row.rating.toFixed(2) }}</template></el-table-column><el-table-column prop="votes" :label="$t('评价人数')" width="90" />
    </el-table>
  </PageCard>
</template>
<script setup>
import { onMounted, ref } from 'vue'
import { useRoute } from 'vue-router'
import { Search } from '@lucide/vue'
import { get, latest } from '../../api'
const fetchList = latest(get)
const q = ref(useRoute().query.q || ''), items = ref([]), ds = ref('')
async function load() { const r = await fetchList('/teachers', { q: q.value }); items.value = r.data.items; ds.value = r.ds }
onMounted(load)
</script>
