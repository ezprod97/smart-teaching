// All calls to the C++ back end. Resolves to { data, ds }; ds names the data structure that answered.
import axios from 'axios'
import { ElMessage } from 'element-plus'
import router from './router'
import { tr } from './i18n'
import { session } from './session'

const http = axios.create({ baseURL: '/api', timeout: 30000 })
http.interceptors.request.use((c) => {
  const t = session.get('token')
  if (t) c.headers.Authorization = 'Bearer ' + t
  return c
})
http.interceptors.response.use(
  (r) => (r.data && r.data.ok ? { data: r.data.data, ds: r.data.ds } : Promise.reject(new Error('返回格式错误'))),
  (e) => {
    const status = e.response?.status
    const message = e.response?.data?.error || '无法连接服务器, 请确认 smart_teaching --serve 正在运行'
    // 401 outside the login page: the server was restarted or the data was reset.
    if (status === 401 && session.get('token')) {
      session.clear()
      router.push('/login')
      ElMessage.warning(tr('登录已失效, 请重新登录'))
    } else if (!e.config?.quiet) ElMessage.error(tr(message))
    return Promise.reject(Object.assign(new Error(message), { status }))
  }
)
export const get = (url, params, options) => http.get(url, { params, ...options })
export const post = (url, body = {}, options) => http.post(url, body, options)

// Wraps a request function so that every caller gets the answer of the newest call. Without this a
// slow older answer could overwrite a newer search. Use one wrapper per piece of page state.
export function latest(request) {
  let newest
  return (...args) => {
    const mine = request(...args).then(
      (r) => (mine === newest ? r : newest),
      (e) => (mine === newest ? Promise.reject(e) : newest)
    )
    return (newest = mine)
  }
}
