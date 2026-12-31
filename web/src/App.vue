<template><el-config-provider :locale="lang === 'en' ? en : zhCn"><router-view /></el-config-provider></template>
<script setup>
import en from 'element-plus/es/locale/lang/en'
import zhCn from 'element-plus/es/locale/lang/zh-cn'
import { lang } from './i18n'
</script>
