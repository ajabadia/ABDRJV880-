import { defineConfig } from 'vite';
import fs from 'node:fs';
import path from 'node:path';

function copyStaticAssetsPlugin() {
  const copyDir = (srcDir, dstDir) => {
    if (!fs.existsSync(srcDir)) return;
    fs.mkdirSync(dstDir, { recursive: true });
    for (const entry of fs.readdirSync(srcDir, { withFileTypes: true })) {
      const s = path.join(srcDir, entry.name);
      const d = path.join(dstDir, entry.name);
      if (entry.isDirectory()) copyDir(s, d);
      else fs.copyFileSync(s, d);
    }
  };
  return {
    name: 'abdrjv880-copy-static',
    configureServer(server) {
      server.middlewares.use('/banks', (req, res, next) => {
        const rel = decodeURIComponent((req.url || '/').split('?')[0]).replace(/^\/+/, '');
        const candidates = [path.resolve(__dirname, 'WebUI/public/banks', rel), path.resolve(__dirname, rel)];
        const hit = candidates.find((p) => fs.existsSync(p) && fs.statSync(p).isFile());
        if (!hit) return next();
        res.setHeader('Content-Type', hit.endsWith('.json') ? 'application/json' : 'application/octet-stream');
        fs.createReadStream(hit).pipe(res);
      });
    },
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
      copyDir(path.resolve(__dirname, 'WebUI/public/banks/jv880'), path.join(distDir, 'banks/jv880'));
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
