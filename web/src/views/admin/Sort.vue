<template>
  <PageCard title="排序" :ds="ds">
    <div class="toolbar">
      <el-radio-group v-model="target" @change="key = Object.keys(KEYS[target])[0]"><el-radio-button value="students">{{ $t('学生') }}</el-radio-button><el-radio-button value="teachers">{{ $t('教师') }}</el-radio-button></el-radio-group>
      <el-select v-model="key" style="width: 150px" :aria-label="$t('关键字')"><el-option v-for="(n, k) in KEYS[target]" :key="k" :label="$t(n)" :value="k" /></el-select>
      <el-select v-if="key === 'course'" v-model="course" style="width: 200px" :aria-label="$t('课程')"><el-option v-for="c in courses" :key="c.id" :label="$t(c.name)" :value="c.id" /></el-select>
      <SortControls v-model:algo="algo" v-model:desc="desc" />
    </div>
    <template v-if="r">
      <p>{{ $t(r.algoName) }} ({{ $t(r.stable ? '稳定' : '不稳定') }}): {{ $t('比较 {a} 次 · 移动 {b} 次', { a: r.comparisons, b: r.moves }) }} · {{ r.ms.toFixed(3) }} ms</p>
      <el-table :data="rows" border stripe>
        <el-table-column type="index" :label="$t('名次')" width="65" :index="(i) => (page - 1) * 10 + i + 1" />
        <el-table-column prop="id" :label="$t('编号')" width="110" /><el-table-column prop="name" :label="$t('姓名')" min-width="110" />
        <el-table-column :label="$t(target === 'students' ? '班级' : '职称')" min-width="110"><template #default="{ row }">{{ $t(row.class ?? row.title) }}</template></el-table-column>
        <el-table-column :label="$t(KEYS[target][shownKey])" width="140"><template #default="{ row }">{{ ['gpa', 'course', 'evaluation'].includes(shownKey) ? row.value.toFixed(2) : row.value }}</template></el-table-column>
      </el-table>
      <el-pagination v-model:current-page="page" class="pager" :total="r.items.length" :page-size="10" layout="total, prev, pager, next" />
    </template>
  </PageCard>
  <PageCard title="性能测试">
    <template #actions><el-button type="primary" :loading="busy" @click="bench" :icon="Play">{{ $t('运行性能测试') }}</el-button></template>
    <p v-if="!b" class="muted">{{ $t('比较 6 种排序算法在 80 / 1000 / 5000 个随机数上的比较次数、移动次数和时间。') }}</p>
    <div v-else class="two">
      <div v-for="[k, t] in [['random', '随机输入'], ['sorted', '已排序输入 (快速排序的最坏情况)']]" :key="k"><h4>{{ $t(t) }}</h4>
        <el-table :data="b[k]" border stripe size="small"><el-table-column :label="$t('算法')" min-width="150"><template #default="{ row }">{{ $t(row.algo) }}</template></el-table-column><el-table-column prop="n" label="n" width="65" /><el-table-column prop="comparisons" :label="$t('比较')" width="120" /><el-table-column prop="moves" :label="$t('移动')" width="100" />
          <el-table-column :label="$t('毫秒')" width="80"><template #default="{ row }">{{ row.ms.toFixed(3) }}</template></el-table-column></el-table></div>
    </div>
  </PageCard>
</template>
<script setup>
import { Play } from '@lucide/vue'
import { computed, onMounted, ref, watch } from 'vue'
import { get, latest } from '../../api'
import SortControls from '../../components/SortControls.vue'
const fetchOrder = latest(get)
const KEYS = { students: { gpa: '绩点', violation: '不良记录严重程度', honours: '荣誉分', course: '课程总评', id: '学号' }, teachers: { evaluation: '授课评价', courses: '任课数', id: '工号' } }
const target = ref('students'), key = ref('gpa'), shownKey = ref('gpa'), algo = ref('heap'), desc = ref(true), course = ref(0), courses = ref([])
const r = ref(null), ds = ref(''), page = ref(1), b = ref(null), busy = ref(false)
const rows = computed(() => r.value.items.slice((page.value - 1) * 10, page.value * 10))
async function load() {
  const want = [target.value, key.value]
  const x = await fetchOrder('/sort', { target: want[0], key: want[1], algo: algo.value, desc: desc.value ? 1 : 0, course: want[1] === 'course' ? course.value : undefined })
  r.value = x.data; ds.value = x.ds; page.value = 1; shownKey.value = want[1]
}
onMounted(async () => { courses.value = (await get('/courses')).data; course.value = courses.value[0]?.id })
watch([target, key, algo, desc, course], load, { immediate: true })
async function bench() { busy.value = true; try { b.value = (await get('/benchmark')).data } finally { busy.value = false } }
</script>
