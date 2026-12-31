<template>
  <div class="two">
    <PageCard title="发布通知" :ds="ds">
      <el-form label-width="80px" @submit.prevent="add">
        <el-form-item :label="$t('标题')"><el-input v-model="f.title" maxlength="60" /></el-form-item>
        <el-form-item :label="$t('内容')"><el-input v-model="f.body" type="textarea" :rows="4" maxlength="500" show-word-limit /></el-form-item>
        <el-form-item :label="$t('优先级')"><el-radio-group v-model="f.priority"><el-radio :value="1">{{ $t('普通') }}</el-radio><el-radio :value="2">{{ $t('重要') }}</el-radio><el-radio :value="3">{{ $t('紧急') }}</el-radio></el-radio-group></el-form-item>
        <el-form-item :label="$t('渠道')"><el-checkbox-group v-model="f.channels"><el-checkbox :value="1">{{ $t('短信') }}</el-checkbox><el-checkbox :value="2">{{ $t('邮件') }}</el-checkbox><el-checkbox :value="4">App</el-checkbox></el-checkbox-group></el-form-item>
        <el-form-item :label="$t('对象')"><el-select v-model="f.target" style="width: 150px"><el-option v-for="(t, i) in ['全体', '全体教师', '全体学生', '某课程']" :key="i" :label="$t(t)" :value="i" /></el-select>
          <el-select v-if="f.target === 3" v-model="f.course" :placeholder="$t('选择课程')" style="width: 200px; margin-left: 12px"><el-option v-for="c in courses" :key="c.id" :label="$t(c.name)" :value="c.id" /></el-select></el-form-item>
        <el-form-item><el-button type="primary" native-type="submit" :icon="ListPlus">{{ $t('加入队列') }}</el-button></el-form-item>
      </el-form>
    </PageCard>
    <PageCard title="发送">
      <p>{{ $t('排队中') }} <b>{{ queued }}</b> {{ $t('条。紧急通知先发送, 同一优先级先进先出。') }}</p>
      <el-button type="primary" :disabled="!queued" :loading="busy" @click="send" :icon="Send">{{ $t('全部发送') }}</el-button>
      <p class="muted">{{ $t('模拟发送: 结果写入 data/outbox_*.txt; 选择 App 渠道的通知会显示在教师和学生的页面上。') }}</p>
      <el-descriptions v-if="r" :title="$t('发送报告')" border :column="2">
        <el-descriptions-item :label="$t('通知')">{{ r.notices }}</el-descriptions-item><el-descriptions-item :label="$t('短信')">{{ r.sms }}</el-descriptions-item>
        <el-descriptions-item :label="$t('邮件')">{{ r.email }}</el-descriptions-item><el-descriptions-item label="App">{{ r.app }}</el-descriptions-item>
        <el-descriptions-item v-if="r.rawBits" :label="$t('短信哈夫曼压缩')" :span="2">{{ r.huffBits }} / {{ r.rawBits }} bit = {{ (100 * r.ratio).toFixed(1) }}%</el-descriptions-item>
      </el-descriptions>
    </PageCard>
  </div>
</template>
<script setup>
import { tr } from '../../i18n'
import { ListPlus, Send } from '@lucide/vue'
import { onMounted, reactive, ref } from 'vue'
import { ElMessage } from 'element-plus'
import { get, post } from '../../api'
const f = reactive({ title: '', body: '', priority: 1, channels: [4], target: 0, course: null })
const courses = ref([]), queued = ref(0), ds = ref(''), r = ref(null), busy = ref(false)
onMounted(async () => { courses.value = (await get('/courses')).data; queued.value = (await get('/overview')).data.counts.queuedNotices })
async function add() {
  const x = await post('/notices', { ...f, channels: f.channels.reduce((a, b) => a | b, 0) })
  queued.value = x.data.queued; ds.value = x.ds; f.title = f.body = ''; ElMessage.success(tr('已加入队列'))
}
async function send() {
  busy.value = true
  try { const x = await post('/notices/dispatch'); r.value = x.data; ds.value = x.ds; queued.value = 0 } finally { busy.value = false }
}
</script>
