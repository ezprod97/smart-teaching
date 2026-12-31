<template>
  <el-container class="shell">
    <el-header class="bar" height="60px">
      <div class="brand"><el-icon :size="30"><GraduationCap /></el-icon><span>{{ $t('智慧教学管理系统') }} — {{ $t(ROLE_NAMES[role]) }}</span></div>
      <div class="who"><span>{{ role === 'admin' ? $t('管理员') : name }} ({{ id }})</span><LangSwitch /><el-button :icon="LogOut" @click="logout">{{ $t('退出') }}</el-button></div>
    </el-header>
    <el-container class="body">
      <el-aside :width="narrow ? '64px' : '210px'" class="side">
        <button class="toggle" :aria-label="$t(narrow ? '展开菜单' : '收起菜单')" @click="narrow = !narrow"><component :is="narrow ? PanelLeftOpen : PanelLeftClose" :size="18" /></button>
        <el-menu :default-active="route.path" :collapse="narrow" :collapse-transition="false" router
                 background-color="#344e41" text-color="#eceae2" active-text-color="#344e41">
          <el-menu-item v-for="m in menus" :key="m.path" :index="`/${role}/${m.path}`">
            <el-icon><component :is="m.icon" /></el-icon><template #title>{{ $t(m.title) }}</template>
          </el-menu-item>
        </el-menu>
      </el-aside>
      <el-main class="main">
        <el-breadcrumb separator=">" class="crumb">
          <el-breadcrumb-item :to="homeOf(role)">{{ $t('首页') }}</el-breadcrumb-item>
          <el-breadcrumb-item v-if="route.path !== homeOf(role)">{{ $t(route.meta.title) }}</el-breadcrumb-item>
        </el-breadcrumb>
        <router-view />
      </el-main>
    </el-container>
  </el-container>
</template>

<script setup>
import { ref } from 'vue'
import { useRoute, useRouter } from 'vue-router'
import { GraduationCap, LogOut, PanelLeftClose, PanelLeftOpen } from '@lucide/vue'
import { post } from '../api'
import LangSwitch from '../components/LangSwitch.vue'
import { MENUS, homeOf } from '../menus'
import { ROLE_NAMES, session } from '../session'

const route = useRoute(), router = useRouter()
const role = session.get('role'), name = session.get('name'), id = session.get('id')
const menus = MENUS[role] || []
const narrow = ref(window.innerWidth < 900)

async function logout() {
  await post('/logout', {}, { quiet: true }).catch(() => {})
  session.clear()
  router.push('/login')
}
</script>

<style scoped>
.shell { height: 100%; }
.body { min-height: 0; }
.bar { background: var(--bar); color: #fff; display: flex; align-items: center; justify-content: space-between; }
.brand { display: flex; align-items: center; gap: 12px; font-size: 20px; white-space: nowrap; overflow: hidden; }
.who { display: flex; align-items: center; gap: 12px; font-size: 14px; white-space: nowrap; }
.side { background: var(--bar); overflow-x: hidden; }
.side .el-menu { border-right: none; }
.side .el-menu-item { height: 44px; margin: 4px 8px; border-radius: 10px; }
.side .el-menu-item:hover { background: var(--hunter); }
.side .el-menu-item.is-active { background: var(--sand); font-weight: 600; }
.side .el-menu--collapse .el-menu-item { padding: 0 !important; justify-content: center; }
.who .el-button { margin-left: 0; --el-button-bg-color: transparent; --el-button-text-color: #fff; --el-button-border-color: var(--sage); --el-button-hover-bg-color: var(--fern); --el-button-hover-text-color: #fff; --el-button-hover-border-color: var(--sage); }
.toggle { width: 100%; border: 0; background: transparent; color: var(--sage); height: 36px; cursor: pointer; }
.main { background: var(--page); padding: 20px; }
.crumb { margin-bottom: 16px; }
/* Small windows: shorten the title with … and leave out the user name */
.brand { min-width: 0; margin-right: 16px; }
.brand span { overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
.who { flex-shrink: 0; }
@media (max-width: 600px) { .who > span { display: none; } .brand { font-size: 15px; } }
</style>
