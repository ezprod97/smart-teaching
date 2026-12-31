<template>
  <PageCard title="考勤录入" :ds="ds">
    <div class="toolbar"><CoursePicker v-model="course" /><span class="muted">{{ $t('点击格子切换: 出勤 → 迟到 → 请假 → 缺勤') }}</span></div>
    <div v-if="d" class="scroll">
      <table>
        <thead><tr><th class="name">{{ $t('学生') }}</th><th>{{ $t('出勤率') }}</th><th v-for="n in d.sessions" :key="n">{{ n }}</th></tr></thead>
        <tbody><tr v-for="s in rows" :key="s.id"><td class="name">{{ s.id }} {{ s.name }}</td><td>{{ (100 * s.rate).toFixed(1) }}%</td>
          <td v-for="n in d.sessions" :key="n"><button :class="'s' + at(s.id, n)" :disabled="busy" :title="`${s.name} ${$t('第 {n} 次课', { n })}: ${$t(FULL[at(s.id, n)])}`" @click="cycle(s, n)">{{ $t('出迟假缺'[at(s.id, n)]) }}</button></td></tr></tbody>
      </table>
    </div>
    <el-pagination v-if="d" v-model:current-page="page" v-model:page-size="size" class="pager" :total="d.students.length" :page-sizes="[5, 10, 20]" layout="total, sizes, prev, pager, next" />
  </PageCard>
  <PageCard title="某次课缺勤名单" :ds="absentDs">
    <div v-if="d" class="toolbar"><span>{{ $t('第') }}</span><el-select v-model="session" style="width: 90px" :aria-label="$t('课次')"><el-option v-for="n in d.sessions" :key="n" :label="n" :value="n" /></el-select><span>{{ $t('次课, 缺勤 {n} 人', { n: absent.length }) }}</span></div>
    <el-tag v-for="s in absent" :key="s.id" type="danger" style="margin: 0 8px 8px 0">{{ s.id }} {{ s.name }}</el-tag>
  </PageCard>
</template>
<script setup>
import { computed, ref, watch } from 'vue'
import { get, latest, post } from '../../api'
import CoursePicker from '../../components/CoursePicker.vue'
const fetchAbsent = latest(get), fetchGrid = latest(get)
const FULL = ['到课', '迟到', '请假', '缺勤']
const course = ref(null), d = ref(null), cells = ref({}), ds = ref(''), busy = ref(false), page = ref(1), size = ref(10), session = ref(1), absent = ref([]), absentDs = ref('')
const rows = computed(() => d.value.students.slice((page.value - 1) * size.value, page.value * size.value))
const at = (sid, n) => cells.value[sid + '/' + n] || 0
async function load() {
  const r = await fetchGrid('/attendance', { course: course.value })
  cells.value = Object.fromEntries(r.data.cells.map((c) => [c.sid + '/' + c.session, c.status])); d.value = r.data; ds.value = r.ds
}
async function loadAbsent() { const r = await fetchAbsent('/attendance/absentees', { course: course.value, session: session.value }); absent.value = r.data.students; absentDs.value = r.ds }
watch(course, () => { page.value = 1; load(); loadAbsent() })
watch(session, loadAbsent)
async function cycle(s, n) {
  const status = (at(s.id, n) + 1) % 4
  busy.value = true
  try { const r = await post('/attendance', { course: course.value, session: n, sid: s.id, status }); cells.value[s.id + '/' + n] = status; s.rate = r.data.rate; ds.value = r.ds; if (n === session.value) loadAbsent() }
  finally { busy.value = false }
}
</script>
<style scoped>
.scroll { overflow-x: auto; }
table { border-collapse: collapse; font-size: 13px; }
th, td { border: 1px solid var(--line); padding: 5px; text-align: center; white-space: nowrap; }
th { color: #667066; min-width: 28px; }
.name { text-align: left; position: sticky; left: 0; background: #fff; }
button { width: 28px; height: 28px; border: 0; border-radius: 4px; cursor: pointer; background: #f1f0ea; color: #667066; }
.s1 { background: var(--el-color-warning); color: #fff; } .s2 { background: var(--sage); color: var(--pine); } .s3 { background: var(--el-color-danger); color: #fff; }
</style>
