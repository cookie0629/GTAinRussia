import { defineConfig } from 'vite'
import { gameApi } from './server/api.ts'
export default defineConfig({
  plugins: [
    {
      name: 'city-api',
      configureServer(server) {
        const api = gameApi()
        server.middlewares.use(api.middleware)
        server.httpServer?.once('close', api.close)
      },
    },
  ],
  build: {
    chunkSizeWarningLimit: 1700,
    rollupOptions: { output: { manualChunks: { phaser: ['phaser'] } } },
  },
})
