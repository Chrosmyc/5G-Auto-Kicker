import path from 'path';
import { defineConfig } from 'vite';

export default defineConfig({
  root: path.resolve(__dirname, 'demo'),

  server: {
    host: '127.0.0.1',
  }
});