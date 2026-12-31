<template>
  <PageCard title="我要提问" :ds="ds"><div class="toolbar"><CoursePicker v-model="course" /></div>
    <el-input v-model="text" type="textarea" :rows="4" :placeholder="$t('请输入问题')" /><el-button type="primary" style="margin-top: 12px" :loading="busy" @click="ask" :icon="Send">{{ $t('提问') }}</el-button></PageCard>
  <PageCard title="我的问题">
    <el-empty v-if="!items.length" :description="$t('还没有提问')" :image-size="70" />
    <div v-for="q in items" :key="q.id" class="q"><div><el-tag effect="plain">{{ $t(q.courseName) }}</el-tag> <b class="pre">{{ q.text }}</b></div><div v-if="q.answer" class="pre">{{ $t('答 ({tid}):', { tid: q.tid }) }} {{ q.answer }}</div><div v-else class="muted">{{ $t('等待回答') }}</div></div>
  </PageCard>
</template>
<script setup>
import { tr } from '../../i18n'
import { Send } from '@lucide/vue'
import { onMounted, ref } from 'vue'
import { ElMessage } from 'element-plus'
import { get, post } from '../../api'
import CoursePicker from '../../components/CoursePicker.vue'
const course = ref(null), text = ref(''), items = ref([]), ds = ref(''), busy = ref(false)
async function load() { items.value = (await get('/questions/mine')).data.reverse() }
onMounted(load)
async function ask() {
  busy.value = true
  try { const r = await post('/questions', { course: course.value, text: text.value }); ds.value = r.ds; text.value = ''; ElMessage.success(tr('已提交, 排在第 {n} 位', { n: r.data.pending })); load() } finally { busy.value = false }
}
</script>
<style scoped>.q { padding: 12px 0; border-bottom: 1px solid var(--line); line-height: 1.9; }</style>
