<template>
  <PageCard title="作业提交" :ds="ds">
    <div class="toolbar"><CoursePicker v-model="course" /></div>
    <el-table :data="items" border stripe>
      <el-table-column :label="$t('作业')" min-width="200"><template #default="{ row }">{{ $t(row.title) }}</template></el-table-column><el-table-column prop="due" :label="$t('截止日期')" width="120" />
      <el-table-column :label="$t('状态')" width="100"><template #default="{ row }"><el-tag :type="!row.mine ? 'danger' : row.mine.grade < 0 ? 'warning' : 'success'">{{ $t(!row.mine ? '未提交' : row.mine.grade < 0 ? '待批改' : '已批改') }}</el-tag></template></el-table-column>
      <el-table-column :label="$t('分数')" width="75"><template #default="{ row }">{{ row.mine && row.mine.grade >= 0 ? row.mine.grade : '—' }}</template></el-table-column><el-table-column :label="$t('评语')" min-width="140"><template #default="{ row }">{{ row.mine?.comment }}</template></el-table-column>
      <el-table-column :label="$t('操作')" width="90"><template #default="{ row }"><el-button v-if="!row.mine" type="primary" size="small" @click="open(row)">{{ $t('提交') }}</el-button></template></el-table-column>
    </el-table>
  </PageCard>
  <el-dialog v-model="dialog" :title="$t(hw?.title)" width="min(560px, 95vw)"><el-input v-model="content" type="textarea" :rows="8" :placeholder="$t('请输入作业内容')" /><p class="muted">{{ $t('每次作业只能提交一次。') }}</p>
    <template #footer><el-button @click="dialog = false">{{ $t('取消') }}</el-button><el-button type="primary" :loading="busy" @click="submit">{{ $t('提交') }}</el-button></template></el-dialog>
</template>
<script setup>
import { tr } from '../../i18n'
import { ref, watch } from 'vue'
import { ElMessage } from 'element-plus'
import { get, latest, post } from '../../api'
import CoursePicker from '../../components/CoursePicker.vue'
const fetchList = latest(get)
const course = ref(null), items = ref([]), ds = ref(''), dialog = ref(false), hw = ref(null), content = ref(''), busy = ref(false)
async function load() { const r = await fetchList('/homework', { course: course.value }); items.value = r.data; ds.value = r.ds }
watch(course, load)
function open(row) { hw.value = row; content.value = ''; dialog.value = true }
async function submit() {
  busy.value = true
  try { const r = await post(`/homework/${hw.value.id}/submit`, { content: content.value }); dialog.value = false; ElMessage.success(tr('已提交, 前面还有 {n} 份待批改', { n: r.data.pending - 1 })); await load(); ds.value = r.ds } finally { busy.value = false }
}
</script>
