<template>
  <div v-if="s">
    <h2>{{ $t('欢迎, {name}', { name: s.name }) }}</h2>
    <div class="stats"><StatCard label="绩点" :value="s.gpa.toFixed(2)" /><StatCard label="荣誉分" :value="s.honours" /><StatCard label="不良记录" :value="s.violations" :alert="s.violations > 0" /><StatCard label="选课数" :value="s.scores.length" /></div>
    <PageCard title="我的信息" :ds="ds"><el-descriptions border :column="2"><el-descriptions-item :label="$t('学号')">{{ s.id }}</el-descriptions-item><el-descriptions-item :label="$t('班级')">{{ s.class }}</el-descriptions-item><el-descriptions-item :label="$t('专业')">{{ $t(s.major) }}</el-descriptions-item><el-descriptions-item :label="$t('电话')">{{ s.phone }}</el-descriptions-item></el-descriptions></PageCard>
    <PageCard title="我的课程"><el-tag v-for="c in s.scores" :key="c.course" size="large" effect="plain" style="margin: 0 10px 10px 0">{{ $t(c.courseName) }} · {{ c.teacherName }}</el-tag></PageCard>
    <PageCard title="获奖与记录"><RecordTable :items="s.records" /></PageCard>
  </div>
</template>
<script setup>
import { onMounted, ref } from 'vue'
import { get } from '../../api'
import { session } from '../../session'
import RecordTable from '../../components/RecordTable.vue'
import StatCard from '../../components/StatCard.vue'
const s = ref(null), ds = ref('')
onMounted(async () => { const r = await get('/students/' + session.get('id')); s.value = r.data; ds.value = r.ds })
</script>
