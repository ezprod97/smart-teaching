<template>
  <PageCard title="总评公式" :ds="ds">
    <el-descriptions v-if="f" border :column="1"><el-descriptions-item :label="$t('中缀表达式')" width="120px">{{ f.text }}</el-descriptions-item><el-descriptions-item :label="$t('后缀表达式')">{{ f.postfix }}</el-descriptions-item></el-descriptions>
    <h4>{{ $t('修改公式') }}</h4>
    <div class="toolbar"><el-input v-model="text" style="width: 480px; max-width: 100%" :aria-label="$t('公式')" @keyup.enter="save" /><el-button type="primary" :loading="busy" @click="save" :icon="Save">{{ $t('保存') }}</el-button></div>
    <el-alert v-if="error" :title="$t(error)" type="error" :closable="false" />
    <p class="muted">{{ $t('变量: usual 平时, exam 期末, hw 作业, attend 出勤 (都是 0~100)。可用 + - * / 和括号。保存后全部总评和绩点立即重新计算。') }}</p>
  </PageCard>
</template>
<script setup>
import { tr } from '../../i18n'
import { Save } from '@lucide/vue'
import { onMounted, ref } from 'vue'
import { ElMessage } from 'element-plus'
import { get, post } from '../../api'
const f = ref(null), text = ref(''), ds = ref(''), error = ref(''), busy = ref(false)
function show(r) { f.value = r.data; text.value = r.data.text; ds.value = r.ds }
onMounted(async () => show(await get('/formula')))
async function save() {
  error.value = ''; busy.value = true
  try { show(await post('/formula', { text: text.value }, { quiet: true })); ElMessage.success(tr('已保存')) } catch (e) { error.value = e.message } finally { busy.value = false }
}
</script>
