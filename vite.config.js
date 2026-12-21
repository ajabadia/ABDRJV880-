import { defineConfig } from 'vite';
import fs from 'node:fs';
import path from 'node:path';

function copyStaticAssetsPlugin() {
  return {
    name: 'abdrjv880-copy-static',
    closeBundle() {
      const distDir = path.resolve(__dirname, 'WebUI/dist');
      const copyFile = (src, rel) => {
        if (!fs.existsSync(src)) return;
        const dst = path.join(distDir, rel);
        fs.mkdirSync(path.dirname(dst), { recursive: true });
        fs.copyFileSync(src, dst);
      };
      copyFile(path.resolve(__dirname, '../ABDShared/Assets/models/roland-jv880.webp'), 'assets/models/roland-jv880.webp');
      copyFile(path.resolve(__dirname, 'WebUI/src/wasm/abdrjv880_dsp.wasm'), 'wasm/abdrjv880_dsp.wasm');
      copyFile(path.resolve(__dirname, 'WebUI/src/wasm/jv880Worklet.js'), 'wasm/jv880Worklet.js');
      copyFile(path.resolve(__dirname, 'Roland_JV880.abdbank'), 'banks/Roland_JV880.abdbank');
    },
  };
}

export default defineConfig({
  root: 'WebUI',
  base: './',
  plugins: [copyStaticAssetsPlugin()],
  build: { outDir: 'dist', emptyOutDir: true },
  server: { port: 5364, fs: { allow: [path.resolve(__dirname, '..')] } },
});
