<template>
  <PageCard title="数据管理">
    <h4>{{ $t('保存') }}</h4><p class="muted">{{ $t('每次修改都会自动保存到 data/ 中的 CSV 文件, 这里可以手动再保存一次。') }}</p>
    <el-button type="primary" @click="save" :icon="Save">{{ $t('保存') }}</el-button>
    <h4>{{ $t('重置示例数据') }}</h4><p class="muted">{{ $t('重新生成 6 门课程、18 位教师和指定人数的学生。') }}<b class="danger">{{ $t('现有的全部修改都会丢失') }}</b>{{ $t(', 其他用户需要重新登录。') }}</p>
    <div class="toolbar"><span>{{ $t('学生人数') }}</span><el-input-number v-model="n" :min="70" :max="1000" /><el-button type="danger" :loading="busy" @click="reset" :icon="RotateCcw">{{ $t('重置') }}</el-button></div>
  </PageCard>
</template>
<script setup>
import { tr } from '../../i18n'
import { Save, RotateCcw } from '@lucide/vue'
import { ref } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import { post } from '../../api'
const n = ref(80), busy = ref(false)
async function save() { await post('/data/save'); ElMessage.success(tr('已保存')) }
async function reset() {
  try { await ElMessageBox.confirm(tr('全部成绩、作业、考勤和记录的修改都会丢失, 无法恢复。确定重置?'), tr('重置示例数据'), { type: 'warning', confirmButtonText: tr('重置'), cancelButtonText: tr('取消') }) } catch { return }
  busy.value = true
  try { const { data } = await post('/data/reset', { students: n.value ?? 80 }); ElMessage.success(tr('已生成 {n} 名学生', { n: data.students })) } finally { busy.value = false }
}
</script>
