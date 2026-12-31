<template>
  <PageCard title="成绩录入" :ds="ds">
    <template #actions><el-button :icon="Undo2" :disabled="!d?.undoDepth || busy" @click="undo">{{ $t('撤销 ({n})', { n: d?.undoDepth ?? 0 }) }}</el-button></template>
    <div class="toolbar"><CoursePicker v-model="course" /><span v-if="d" class="muted">{{ $t('总评') }} = {{ d.formula }}</span></div>
    <el-table v-if="d" :data="rows" border stripe row-key="sid">
      <el-table-column prop="sid" :label="$t('学号')" width="110" /><el-table-column prop="name" :label="$t('姓名')" min-width="100" />
      <el-table-column v-for="c in [['usual', '平时'], ['exam', '期末']]" :key="c[0]" :label="$t(c[1])" width="135"><template #default="{ row }">
        <el-input-number :model-value="row[c[0]]" :min="0" :max="100" :precision="1" :controls="false" :disabled="busy" size="small" style="width: 100px" :aria-label="row.name + $t(c[1])" @change="save(row, c[0], $event)" /></template></el-table-column>
      <el-table-column v-for="c in [['hw', '作业'], ['attend', '出勤'], ['total', '总评'], ['gradePoint', '绩点']]" :key="c[0]" :label="$t(c[1])" width="115"><template #default="{ row }"><span :class="{ danger: c[0] === 'total' && row.total < 60 }">{{ row[c[0]].toFixed(1) }}</span></template></el-table-column>
    </el-table>
    <el-pagination v-if="d" v-model:current-page="page" v-model:page-size="size" class="pager" :total="d.items.length" :page-sizes="[5, 10, 20]" layout="total, sizes, prev, pager, next" />
    <p class="muted">{{ $t('修改后自动保存。作业和出勤由系统计算。') }}</p>
  </PageCard>
</template>
<script setup>
import { computed, ref, watch } from 'vue'
import { Undo2 } from '@lucide/vue'
import { get, latest, post } from '../../api'
import CoursePicker from '../../components/CoursePicker.vue'
const fetchScores = latest(get)
const course = ref(null), d = ref(null), ds = ref(''), busy = ref(false), page = ref(1), size = ref(10)
const rows = computed(() => d.value.items.slice((page.value - 1) * size.value, page.value * size.value))
function show(r) { d.value = r.data; ds.value = r.ds }
async function load() { show(await fetchScores('/scores', { course: course.value })) }
watch(course, () => { page.value = 1; load() })
async function send(url, body) { busy.value = true; try { show(await post(url, { course: course.value, ...body })) } catch { await load().catch(() => {}) } finally { busy.value = false } }
const save = (row, field, value) => (value == null ? load() : send('/scores', { sid: row.sid, usual: row.usual, exam: row.exam, [field]: value }))
const undo = () => send('/scores/undo')
</script>
