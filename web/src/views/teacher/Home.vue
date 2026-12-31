<template>
  <PageCard :title="$t('欢迎, {name}', { name })" icon="教师">
    <div v-for="c in courses" :key="c.id"><h4>{{ $t(c.name) }} <span class="muted">{{ c.code }}</span></h4>
      <div class="stats">
        <router-link to="/teacher/grading"><StatCard label="待批改作业" :value="c.pendingGrading" /></router-link>
        <router-link to="/teacher/questions"><StatCard label="待回答问题" :value="c.pendingQuestions" /></router-link>
      </div></div>
  </PageCard>
  <PageCard title="通知"><NoticeList /></PageCard>
</template>
<script setup>
import { onMounted, ref } from 'vue'
import { get } from '../../api'
import { session } from '../../session'
import NoticeList from '../../components/NoticeList.vue'
import StatCard from '../../components/StatCard.vue'
const name = session.get('name'), courses = ref([])
onMounted(async () => { courses.value = (await get('/me')).data.courses })
</script>
<style scoped>a { color: inherit; text-decoration: none; }</style>
