import { createRouter, createWebHashHistory } from 'vue-router'
import { MENUS, homeOf } from './menus'
import { session } from './session'
import MainLayout from './layouts/MainLayout.vue'

const views = import.meta.glob('./views/*/*.vue')
const routes = Object.entries(MENUS).map(([role, items]) => ({
  path: '/' + role,
  component: MainLayout,
  redirect: homeOf(role),
  children: items.map((m) => ({ path: m.path, component: views[`./views/${role}/${m.view}.vue`], meta: { title: m.title } }))
}))

const router = createRouter({
  history: createWebHashHistory(),
  routes: [
    { path: '/login', component: () => import('./views/Login.vue') },
    ...routes,
    { path: '/:rest(.*)*', redirect: () => homeOf(session.get('role')) }
  ]
})
router.beforeEach((to) => {
  const role = session.get('token') ? session.get('role') : ''
  if (!role) return to.path === '/login' ? true : '/login'
  return to.path.split('/')[1] === role ? true : homeOf(role)
})
export default router
