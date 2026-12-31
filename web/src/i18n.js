// Two interface languages. The Chinese text is the key; en.js holds the English.
//   tr('已生成 {n} 名学生', { n: 80 })   in scripts, $t(...) in templates
// Text without a translation (names, homework content, notices) is shown as it is.
import { ref, watchEffect } from 'vue'
import { EN, PATTERNS } from './en'

export const lang = ref(localStorage.getItem('lang') === 'en' ? 'en' : 'zh')
export const toggleLang = () => { lang.value = lang.value === 'zh' ? 'en' : 'zh' }

export function tr(text, params = {}) {
  let s = text ?? ''
  if (lang.value === 'en') s = EN[s] ?? PATTERNS.reduce((x, [from, to]) => x.replace(from, to), s)
  return s.replace(/\{(\w+)\}/g, (m, k) => (k in params ? params[k] : m))
}

watchEffect(() => {
  localStorage.setItem('lang', lang.value)
  document.documentElement.lang = lang.value === 'en' ? 'en' : 'zh-CN'
  document.title = tr('智慧教学管理系统')
})
