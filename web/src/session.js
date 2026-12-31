// Who is logged in. sessionStorage: closing the tab logs out.
const KEYS = ['token', 'role', 'id', 'name']
export const session = {
  get: (k) => sessionStorage.getItem(k) || '',
  save: (s) => KEYS.forEach((k) => sessionStorage.setItem(k, s[k])),
  clear: () => sessionStorage.clear()
}
export const ROLE_NAMES = { admin: '管理员', teacher: '教师', student: '学生' }
