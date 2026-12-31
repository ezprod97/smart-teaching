<template>
  <PageCard title="学生管理" :ds="ds">
    <div class="toolbar">
      <el-input v-model.trim="q" :placeholder="$t('请输入关键词')" clearable style="width: 420px; max-width: 100%" @keyup.enter="search" @clear="search">
        <template #prepend><el-select v-model="field" style="width: 125px"><el-option :label="$t('学号')" value="id" /><el-option :label="$t('姓名')" value="name" /><el-option :label="$t('班级')" value="class" /><el-option :label="$t('专业')" value="major" /></el-select></template>
        <template #append><el-button :icon="Search" :aria-label="$t('查询')" @click="search" /></template>
      </el-input>
      <el-button :icon="RefreshCw" @click="reset">{{ $t('重置') }}</el-button>
      <el-button type="primary" @click="open(null)" :icon="UserRoundPlus">{{ $t('添加学生') }}</el-button>
    </div>
    <el-table v-loading="busy" :data="items" border stripe>
      <el-table-column type="index" width="55" :index="(i) => (page - 1) * size + i + 1" />
      <el-table-column prop="id" :label="$t('学号')" width="110" /><el-table-column prop="name" :label="$t('姓名')" width="100" />
      <el-table-column :label="$t('专业')" min-width="150"><template #default="{ row }">{{ $t(row.major) }}</template></el-table-column><el-table-column prop="class" :label="$t('班级')" width="110" />
      <el-table-column :label="$t('绩点')" width="75"><template #default="{ row }">{{ row.gpa.toFixed(2) }}</template></el-table-column>
      <el-table-column prop="honours" :label="$t('荣誉分')" width="95" />
      <el-table-column :label="$t('不良记录')" width="105"><template #default="{ row }"><span :class="{ danger: row.violations }">{{ row.violations }}</span></template></el-table-column>
      <el-table-column :label="$t('操作')" width="150"><template #default="{ row }">
        <el-button type="primary" size="small" :icon="Pencil" :aria-label="$t('编辑')" @click="open(row)" /><el-button size="small" @click="detail = row.id">{{ $t('详情') }}</el-button>
      </template></el-table-column>
    </el-table>
    <el-pagination v-model:current-page="page" v-model:page-size="size" class="pager" :total="total" :page-sizes="[5, 10, 20]" layout="total, sizes, prev, pager, next, jumper" @change="load" />
  </PageCard>
  <StudentDetail :id="detail" editable @close="detail = ''" @changed="load" />
  <el-dialog v-model="dialog" :title="$t(isNew ? '添加学生' : '编辑学生')" width="min(480px, 95vw)">
    <el-form ref="formRef" :model="form" :rules="rules" label-width="90px" @submit.prevent="save">
      <el-form-item :label="$t('学号')" prop="id"><el-input v-model.trim="form.id" :disabled="!isNew" maxlength="20" /></el-form-item>
      <el-form-item :label="$t('姓名')" prop="name"><el-input v-model.trim="form.name" /></el-form-item>
      <el-form-item :label="$t('专业')"><el-input v-model.trim="form.major" /></el-form-item><el-form-item :label="$t('班级')"><el-input v-model.trim="form.class" /></el-form-item>
      <el-form-item :label="$t('电话')"><el-input v-model.trim="form.phone" /></el-form-item><el-form-item :label="$t('邮箱')"><el-input v-model.trim="form.email" /></el-form-item>
      <p v-if="isNew" class="muted">{{ $t('新学生会自动选修全部课程 (每门课的第一位教师)。') }}</p>
    </el-form>
    <template #footer><el-button @click="dialog = false">{{ $t('取消') }}</el-button><el-button type="primary" :loading="saving" @click="save">{{ $t('保存') }}</el-button></template>
  </el-dialog>
</template>
<script setup>
import { tr } from '../../i18n'
import { computed, onMounted, reactive, ref } from 'vue'
import { ElMessage } from 'element-plus'
import { Pencil, RefreshCw, Search, UserRoundPlus } from '@lucide/vue'
import { get, latest, post } from '../../api'
import StudentDetail from '../../components/StudentDetail.vue'
const fetchList = latest(get)

const items = ref([]), total = ref(0), page = ref(1), size = ref(10), q = ref(''), field = ref('id'), ds = ref(''), busy = ref(false), detail = ref('')
async function load() {
  busy.value = true
  try { const r = await fetchList('/students', { q: q.value, field: field.value, page: page.value, size: size.value }); items.value = r.data.items; total.value = r.data.total; ds.value = r.ds }
  finally { busy.value = false }
}
function search() { page.value = 1; load() }
function reset() { q.value = ''; field.value = 'id'; search() }
onMounted(load)

const dialog = ref(false), isNew = ref(true), saving = ref(false), formRef = ref()
const form = reactive({ id: '', name: '', major: '', class: '', phone: '', email: '' })
const rules = computed(() => ({ id: [{ required: true, message: tr('请输入学号') }, { pattern: /^[0-9a-zA-Z]+$/, message: tr('只能包含字母和数字') }], name: [{ required: true, message: tr('请输入姓名') }] }))
function open(row) {
  isNew.value = !row
  for (const k in form) form[k] = row ? row[k] : ''
  dialog.value = true
  formRef.value?.clearValidate()
}
async function save() {
  if (!(await formRef.value.validate().catch(() => false))) return
  saving.value = true
  try { const r = await post(isNew.value ? '/students' : '/students/' + form.id, form); dialog.value = false; ElMessage.success(tr('已保存')); await load(); ds.value = r.ds }
  finally { saving.value = false }
}
</script>
