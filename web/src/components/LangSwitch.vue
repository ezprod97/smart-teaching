<!-- Shows the language it switches to. -->
<template><el-button class="lang" :icon="Languages" :aria-label="label" @click="toggleLang">{{ label }}</el-button></template>
<script setup>
import { computed } from 'vue'
import { Languages } from '@lucide/vue'
import { lang, toggleLang } from '../i18n'
const label = computed(() => (lang.value === 'zh' ? 'English' : '中文'))
</script>
