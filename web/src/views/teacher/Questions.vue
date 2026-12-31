<template>
  <PageCard title="答疑" :ds="ds">
    <template #actions><el-button :icon="RefreshCw" @click="load">{{ $t('刷新') }}</el-button></template>
    <div class="toolbar"><CoursePicker v-model="course" /><span>{{ $t('待回答') }} <b>{{ items.length }}</b> {{ $t('个 (先问先答)') }}</span></div>
    <el-empty v-if="loaded && !head" :description="$t('没有待回答的问题')" />
    <template v-if="head">
      <el-descriptions border :column="1"><el-descriptions-item :label="$t('学生')" width="80px">{{ head.sid }} {{ head.name }}</el-descriptions-item><el-descriptions-item :label="$t('问题')"><div class="pre">{{ head.text }}</div></el-descriptions-item></el-descriptions>
      <el-input v-model="answer" type="textarea" :rows="4" :placeholder="$t('请输入回答')" style="margin: 16px 0" /><el-button type="primary" :loading="busy" @click="reply" :icon="Reply">{{ $t('回答') }}</el-button>
    </template>
  </PageCard>
  <PageCard v-if="items.length > 1" title="后续问题"><el-table :data="items.slice(1)" border stripe><el-table-column prop="name" :label="$t('学生')" width="110" /><el-table-column prop="text" :label="$t('问题')" /></el-table></PageCard>
</template>
<script setup>
import { computed, ref, watch } from 'vue'
import { RefreshCw, Reply } from '@lucide/vue'
import { get, latest, post } from '../../api'
import CoursePicker from '../../components/CoursePicker.vue'
const fetchQueue = latest(get)
const course = ref(null), items = ref([]), ds = ref(''), loaded = ref(false), answer = ref(''), busy = ref(false)
const head = computed(() => items.value[0])
function show(r) { items.value = r.data.items; ds.value = r.ds; loaded.value = true }
async function load() { show(await fetchQueue('/questions', { course: course.value })) }
watch(course, load)
async function reply() {
  busy.value = true
  try { show(await post('/questions/next', { course: course.value, answer: answer.value, id: head.value.id })); answer.value = '' }
  catch (e) { if (e.status === 409) load() }
  finally { busy.value = false }
}
</script>
