<!-- Chooses one of my courses and remembers it; hidden when there is only one. -->
<template>
  <el-select v-if="courses.length > 1" :model-value="modelValue" :placeholder="$t('选择课程')" style="width: 220px" @change="pick">
    <el-option v-for="c in courses" :key="c.id" :label="$t(c.name)" :value="c.id" />
  </el-select>
  <el-tag v-else-if="courses.length" effect="plain" size="large">{{ $t(courses[0].name) }}</el-tag>
</template>
<script setup>
import { onMounted, ref } from 'vue'
import { get } from '../api'

defineProps({ modelValue: { type: Number, default: null } })
const emit = defineEmits(['update:modelValue'])
const courses = ref([])
function pick(id) { sessionStorage.setItem('course', id); emit('update:modelValue', id) }
onMounted(async () => {
  courses.value = (await get('/me')).data.courses
  const last = Number(sessionStorage.getItem('course') ?? -1)
  if (courses.value.length) pick(courses.value.some((c) => c.id === last) ? last : courses.value[0].id)
})
</script>
