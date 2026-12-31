<template>
  <PageCard title="综合查询" :ds="ds">
    <el-tabs v-model="mode" @tab-change="hits = null; ds = ''"><el-tab-pane v-for="m in MODES" :key="m[0]" :name="m[0]" :label="$t(m[1])" /></el-tabs>
    <div class="toolbar"><el-input v-model.trim="q" :placeholder="$t(MODES.find((m) => m[0] === mode)[2])" style="width: 380px" @keyup.enter="run"><template #append><el-button :icon="Search" :aria-label="$t('查询')" @click="run" /></template></el-input></div>
    <el-table v-if="hits" :data="hits" border stripe :empty-text="$t('没有找到')">
      <el-table-column :label="$t('类型')" width="95"><template #default="{ row }">{{ $t({ student: '学生', teacher: '教师', course: '课程' }[row.kind]) }}</template></el-table-column>
      <el-table-column :label="$t('编号')" width="110"><template #default="{ row }">{{ row.kind === 'course' ? '—' : row.id }}</template></el-table-column>
      <el-table-column :label="$t('名称')" min-width="150"><template #default="{ row }">{{ $t(row.label) }}</template></el-table-column><el-table-column :label="$t('匹配字段')" min-width="200"><template #default="{ row }">{{ $t(row.field) }}</template></el-table-column><el-table-column prop="distance" :label="$t('编辑距离')" width="110" />
      <el-table-column :label="$t('操作')" width="90"><template #default="{ row }"><el-button size="small" @click="open(row)">{{ $t('详情') }}</el-button></template></el-table-column>
    </el-table>
  </PageCard>
  <StudentDetail :id="detail" editable @close="detail = ''" />
</template>
<script setup>
import { tr } from '../../i18n'
import { ref } from 'vue'
import { useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { Search } from '@lucide/vue'
import { get, latest } from '../../api'
import StudentDetail from '../../components/StudentDetail.vue'
const fetchHits = latest(get)
const MODES = [['fuzzy', '模糊查找', '姓名 / 学号 / 专业 / 班级 / 教师 / 课程, 允许错字'], ['id', '学号精确', '例如 25120008'], ['name', '姓名精确', '例如 张伟'], ['teacher', '工号精确', '例如 T005']]
const router = useRouter(), mode = ref('fuzzy'), q = ref(''), hits = ref(null), ds = ref(''), detail = ref('')
async function run() {
  if (!q.value) return ElMessage.warning(tr('请输入关键词'))
  const r = await fetchHits('/search', { mode: mode.value, q: q.value }); hits.value = r.data.hits; ds.value = r.ds
}
function open(h) {
  if (h.kind === 'student') detail.value = h.id
  else router.push(h.kind === 'teacher' ? { path: '/admin/teachers', query: { q: h.id } } : '/admin/courses')
}
</script>
