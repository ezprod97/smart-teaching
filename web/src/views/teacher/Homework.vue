<template>
  <PageCard title="布置作业">
    <el-form inline @submit.prevent="add"><el-form-item :label="$t('课程')"><CoursePicker v-model="course" /></el-form-item><el-form-item :label="$t('标题')"><el-input v-model="title" style="width: 260px" /></el-form-item>
      <el-form-item :label="$t('截止日期')"><el-date-picker v-model="due" value-format="YYYY-MM-DD" style="width: 160px" /></el-form-item><el-form-item><el-button type="primary" native-type="submit" :icon="Plus">{{ $t('布置') }}</el-button></el-form-item></el-form>
  </PageCard>
  <PageCard title="作业列表" :ds="ds">
    <el-table :data="items" border stripe><el-table-column prop="id" :label="$t('编号')" width="70" /><el-table-column :label="$t('标题')" min-width="220"><template #default="{ row }">{{ $t(row.title) }}</template></el-table-column><el-table-column prop="tid" :label="$t('布置教师')" width="120" /><el-table-column prop="due" :label="$t('截止日期')" width="120" /><el-table-column prop="submitted" :label="$t('已提交')" width="105" /><el-table-column prop="graded" :label="$t('已批改')" width="105" /></el-table>
  </PageCard>
</template>
<script setup>
import { tr } from '../../i18n'
import { Plus } from '@lucide/vue'
import { ref, watch } from 'vue'
import { ElMessage } from 'element-plus'
import { get, latest, post } from '../../api'
import CoursePicker from '../../components/CoursePicker.vue'
const fetchList = latest(get)
const course = ref(null), title = ref(''), due = ref(''), items = ref([]), ds = ref('')
async function load() { const r = await fetchList('/homework', { course: course.value }); items.value = r.data; ds.value = r.ds }
watch(course, load)
async function add() { await post('/homework', { course: course.value, title: title.value, due: due.value || '' }); title.value = ''; ElMessage.success(tr('已布置')); load() }
</script>
