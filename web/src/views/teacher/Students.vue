<template>
  <PageCard title="学生名单" :ds="ds">
    <div class="toolbar"><CoursePicker v-model="course" /><el-input v-model.trim="q" :placeholder="$t('按姓名查找')" clearable style="width: 240px" @keyup.enter="search" @clear="search" /><el-button :icon="Search" @click="search">{{ $t('查询') }}</el-button></div>
    <el-table :data="items" border stripe>
      <el-table-column prop="id" :label="$t('学号')" width="110" /><el-table-column prop="name" :label="$t('姓名')" width="110" /><el-table-column :label="$t('专业')" min-width="150"><template #default="{ row }">{{ $t(row.major) }}</template></el-table-column><el-table-column prop="class" :label="$t('班级')" width="110" />
      <el-table-column :label="$t('绩点')" width="80"><template #default="{ row }">{{ row.gpa.toFixed(2) }}</template></el-table-column>
      <el-table-column :label="$t('操作')" width="90"><template #default="{ row }"><el-button size="small" @click="detail = row.id">{{ $t('详情') }}</el-button></template></el-table-column>
    </el-table>
    <el-pagination v-model:current-page="page" v-model:page-size="size" class="pager" :total="total" :page-sizes="[5, 10, 20]" layout="total, sizes, prev, pager, next" @change="load" />
  </PageCard>
  <StudentDetail :id="detail" @close="detail = ''" />
</template>
<script setup>
import { ref, watch } from 'vue'
import { Search } from '@lucide/vue'
import { get, latest } from '../../api'
import CoursePicker from '../../components/CoursePicker.vue'
import StudentDetail from '../../components/StudentDetail.vue'
const fetchList = latest(get)
const course = ref(null), q = ref(''), items = ref([]), total = ref(0), page = ref(1), size = ref(10), ds = ref(''), detail = ref('')
async function load() { const r = await fetchList('/students', { course: course.value, q: q.value, field: 'name', page: page.value, size: size.value }); items.value = r.data.items; total.value = r.data.total; ds.value = r.ds }
function search() { page.value = 1; load() }
watch(course, search)
</script>
