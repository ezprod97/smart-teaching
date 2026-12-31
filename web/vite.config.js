import { defineConfig } from 'vite'
import vue from '@vitejs/plugin-vue'

// The C++ back end: ./build/smart_teaching --serve
export default defineConfig({
  plugins: [vue()],
  server: { port: 5173, proxy: { '/api': 'http://127.0.0.1:8088' } },
  build: { chunkSizeWarningLimit: 1200 }
})
