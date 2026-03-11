import { sveltekit } from '@sveltejs/kit/vite';
import { defineConfig } from 'vite';

export default defineConfig({
  plugins: [sveltekit()],
  optimizeDeps: {
    exclude: ['@threlte/core', '@threlte/extras', 'three'],
    include: ['tweakpane', '@threlte/extras > tweakpane']
  },
  ssr: {
    external: ['better-sqlite3']
  },
  server: {
    fs: { allow: ['..'] }
  }
});
