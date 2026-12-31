import { createApp } from 'vue'
import ElementPlus from 'element-plus'
import 'element-plus/dist/index.css'
import './styles.css'
import App from './App.vue'
import router from './router'
import { tr } from './i18n'
import DsTag from './components/DsTag.vue'
import PageCard from './components/PageCard.vue'

const app = createApp(App)
app.config.globalProperties.$t = tr
app.use(ElementPlus).use(router)
  .component('DsTag', DsTag).component('PageCard', PageCard).mount('#app')
