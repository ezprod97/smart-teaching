<!-- Drawer with one student's profile, scores and records. The admin may also change the records. -->
<template>
  <el-drawer :model-value="!!id" size="min(820px, 95vw)" @close="$emit('close')">
    <template #header><div class="head"><b>{{ $t('学生详情') }}</b><DsTag :text="ds" /></div></template>
    <div v-if="s">
      <el-descriptions border :column="2">
        <el-descriptions-item :label="$t('学号')">{{ s.id }}</el-descriptions-item><el-descriptions-item :label="$t('姓名')">{{ s.name }}</el-descriptions-item>
        <el-descriptions-item :label="$t('专业')">{{ $t(s.major) }}</el-descriptions-item><el-descriptions-item :label="$t('班级')">{{ s.class }}</el-descriptions-item>
        <el-descriptions-item :label="$t('电话')">{{ s.phone }}</el-descriptions-item><el-descriptions-item :label="$t('邮箱')">{{ s.email }}</el-descriptions-item>
        <el-descriptions-item :label="$t('绩点')">{{ s.gpa.toFixed(2) }}</el-descriptions-item>
        <el-descriptions-item :label="$t('荣誉分 / 不良记录')">{{ s.honours }} / <span :class="{ danger: s.violations }">{{ s.violations }}</span></el-descriptions-item>
      </el-descriptions>
      <h4>{{ $t('课程成绩') }}</h4><ScoreTable :items="s.scores" />
      <h4>{{ $t('获奖 / 竞赛 / 学术交流 / 不良记录') }}</h4>
      <RecordTable :items="s.records"><el-table-column v-if="editable" :label="$t('操作')" width="70">
        <template #default="{ row }"><el-button type="danger" size="small" :icon="Trash2" :aria-label="$t('删除记录')" @click="remove(row)" /></template>
      </el-table-column></RecordTable>
      <el-form v-if="editable" inline class="add" @submit.prevent="add">
        <el-form-item :label="$t('类型')"><el-select v-model="form.type" style="width: 110px"><el-option v-for="(t, i) in TYPES" :key="i" :label="$t(t)" :value="i" /></el-select></el-form-item>
        <el-form-item :label="$t('名称')"><el-input v-model="form.title" style="width: 170px" /></el-form-item>
        <el-form-item :label="$t('日期')"><el-date-picker v-model="form.date" value-format="YYYY-MM-DD" style="width: 140px" /></el-form-item>
        <el-form-item :label="$t(form.type === 3 ? '严重程度' : '级别')"><el-input-number v-model="form.level" :min="1" :max="5" style="width: 110px" /></el-form-item>
        <el-form-item><el-button type="primary" native-type="submit" :icon="Plus">{{ $t('添加记录') }}</el-button></el-form-item>
      </el-form>
    </div>
  </el-drawer>
</template>
<script setup>
import { tr } from '../i18n'
import { reactive, ref, watch } from 'vue'
import { ElMessageBox } from 'element-plus'
import { Trash2, Plus } from '@lucide/vue'
import { get, post } from '../api'
import RecordTable from './RecordTable.vue'
import ScoreTable from './ScoreTable.vue'

const props = defineProps({ id: { type: String, default: '' }, editable: Boolean })
const emit = defineEmits(['close', 'changed'])
const TYPES = ['获奖', '竞赛', '学术交流', '不良记录']
const s = ref(null), ds = ref(''), form = reactive({ type: 0, title: '', date: '', level: 1 })

async function load() {
  s.value = null
  if (!props.id) return
  try { const r = await get('/students/' + props.id); s.value = r.data; ds.value = r.ds } catch { emit('close') }
}
watch(() => props.id, load, { immediate: true })
async function change(path, body) {
  const r = await post(`/students/${props.id}/${path}`, body)
  await load(); ds.value = r.ds; emit('changed')
}
async function add() { await change('records', { ...form, date: form.date || '' }); form.title = '' }
async function remove(row) {
  const same = s.value.records.filter((r) => r.title === row.title).length
  const ask = same > 1 ? tr('有 {n} 条名称为“{title}”的记录, 将全部删除。', { n: same, title: row.title }) : tr('删除记录“{title}”?', { title: row.title })
  try { await ElMessageBox.confirm(ask, tr('删除记录'), { type: 'warning', confirmButtonText: tr('删除记录'), cancelButtonText: tr('取消') }) } catch { return }
  await change('records/delete', { title: row.title })
}
</script>
<style scoped>.head { display: flex; gap: 12px; align-items: center; } .add { margin-top: 16px; }</style>
