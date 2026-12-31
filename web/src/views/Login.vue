<template>
  <div class="page">
    <LangSwitch class="corner" />
    <h1>{{ $t('智慧教学管理系统') }}</h1>
    <el-card class="box">
      <div class="badge"><el-icon :size="56"><GraduationCap /></el-icon></div>
      <el-form @submit.prevent="login">
        <el-form-item><el-radio-group v-model="form.role" class="roles"><el-radio-button v-for="(n, r) in ROLE_NAMES" :key="r" :value="r">{{ $t(n) }}</el-radio-button></el-radio-group></el-form-item>
        <el-form-item><el-input v-model.trim="form.id" size="large" :prefix-icon="UserRound" :placeholder="$t(hint)" :aria-label="$t('账号')" autofocus /></el-form-item>
        <el-form-item><el-input v-model="form.password" size="large" type="password" show-password :prefix-icon="LockKeyhole" :placeholder="$t('默认密码 123456')" :aria-label="$t('密码')" /></el-form-item>
        <div class="buttons"><el-button type="primary" native-type="submit" :loading="busy" :icon="LogIn">{{ $t('登录') }}</el-button><el-button type="info" @click="reset">{{ $t('重置') }}</el-button></div>
      </el-form>
    </el-card>
  </div>
</template>
<script setup>
import { tr } from '../i18n'
import { computed, reactive, ref } from 'vue'
import { useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { GraduationCap, LockKeyhole, UserRound, LogIn } from '@lucide/vue'
import { post } from '../api'
import LangSwitch from '../components/LangSwitch.vue'
import { homeOf } from '../menus'
import { ROLE_NAMES, session } from '../session'

const router = useRouter(), busy = ref(false)
const form = reactive({ role: 'admin', id: '', password: '' })
const hint = computed(() => ({ admin: '账号 admin', teacher: '工号, 例如 T007', student: '学号, 例如 25120008' })[form.role])
function reset() { form.id = ''; form.password = '' }
async function login() {
  if (!form.id || !form.password) return ElMessage.warning(tr('请输入账号和密码'))
  busy.value = true
  try { const { data } = await post('/login', form); session.save(data); router.push(homeOf(data.role)) }
  catch { /* the message is already shown */ }
  finally { busy.value = false }
}
</script>
<style scoped>
.corner { position: absolute; top: 20px; right: 20px; --el-button-bg-color: transparent; --el-button-text-color: #fff; --el-button-border-color: var(--sage); --el-button-hover-bg-color: var(--fern); --el-button-hover-text-color: #fff; --el-button-hover-border-color: var(--sage); }
.page { min-height: 100%; background: linear-gradient(160deg, #344e41, #3a5a40 50%, #588157); display: flex; flex-direction: column; align-items: center; justify-content: center; gap: 72px; }
h1 { color: #fff; font-weight: 500; letter-spacing: 0.1em; margin: 0; }
.box { width: min(420px, 92vw); overflow: visible; }
.box :deep(.el-card__body) { overflow: visible; }
.badge { width: 110px; height: 110px; margin: -76px auto 20px; border-radius: 50%; background: #fff; color: var(--bar); display: grid; place-items: center; box-shadow: 0 0 10px rgb(0 0 0 / 20%); }
.roles { margin: 0 auto; }
.buttons { text-align: right; }
h1 { text-align: center; }
@media (max-width: 600px) { h1 { font-size: 22px; letter-spacing: 1px; } }
</style>
