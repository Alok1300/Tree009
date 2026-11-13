import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';

// Dev server forwards /api to the C++ backend (default port 8080).
export default defineConfig({
  plugins: [react()],
  server: { proxy: { '/api': process.env.BTREE_API || 'http://localhost:8080' } },
});
