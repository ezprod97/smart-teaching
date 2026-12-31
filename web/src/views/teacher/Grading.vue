<template>
  <PageCard title="作业批改" :ds="ds">
    <template #actions><el-button :icon="RefreshCw" @click="load">{{ $t('刷新') }}</el-button></template>
    <div class="toolbar"><CoursePicker v-model="course" /><span>{{ $t('待批改') }} <b>{{ items.length }}</b> {{ $t('份 (先交先批)') }}</span></div>
    <el-empty v-if="loaded && !head" :description="$t('没有待批改的作业')" />
    <template v-if="head">
      <el-descriptions border :column="2"><el-descriptions-item :label="$t('作业')">{{ $t(head.hwTitle) }}</el-descriptions-item><el-descriptions-item :label="$t('学生')">{{ head.sid }} {{ head.name }}</el-descriptions-item><el-descriptions-item :label="$t('内容')" :span="2"><div class="pre">{{ head.content }}</div></el-descriptions-item></el-descriptions>
      <el-form inline class="form" @submit.prevent="grade"><el-form-item :label="$t('分数')"><el-input-number v-model="score" :min="0" :max="100" /></el-form-item><el-form-item :label="$t('评语')"><el-input v-model="comment" style="width: 300px" /></el-form-item><el-form-item><el-button type="primary" native-type="submit" :loading="busy" :icon="Check">{{ $t('批改') }}</el-button></el-form-item></el-form>
    </template>
  </PageCard>
  <PageCard v-if="items.length > 1" title="后续队列">
    <el-table :data="items.slice(1, 11)" border stripe><el-table-column prop="position" :label="$t('位置')" width="90" /><el-table-column prop="sid" :label="$t('学号')" width="110" /><el-table-column prop="name" :label="$t('姓名')" width="110" /><el-table-column :label="$t('作业')" min-width="220"><template #default="{ row }">{{ $t(row.hwTitle) }}</template></el-table-column></el-table>
    <p v-if="items.length > 11" class="muted">{{ $t('仅显示接下来的 10 份, 共 {n} 份。', { n: items.length }) }}</p>
  </PageCard>
</template>
<script setup>
import { tr } from '../../i18n'
import { computed, ref, watch } from 'vue'
import { ElMessage } from 'element-plus'
import { RefreshCw, Check } from '@lucide/vue'
import { get, latest, post } from '../../api'
import CoursePicker from '../../components/CoursePicker.vue'
const fetchQueue = latest(get)
const course = ref(null), items = ref([]), ds = ref(''), loaded = ref(false), score = ref(), comment = ref(''), busy = ref(false)
const head = computed(() => items.value[0])
function show(r) { items.value = r.data.items; ds.value = r.ds; loaded.value = true }
async function load() { show(await fetchQueue('/grading', { course: course.value })) }
watch(course, load)
async function grade() {
  if (score.value == null) return ElMessage.warning(tr('请输入分数'))
  busy.value = true
  try { show(await post('/grading/next', { course: course.value, grade: score.value, comment: comment.value, hw: head.value.hw, sid: head.value.sid })); score.value = undefined; comment.value = '' }
  catch (e) { if (e.status === 409) load() }      // a colleague graded it first
  finally { busy.value = false }
}
</script>
<style scoped>.form { margin-top: 16px; }</style>
