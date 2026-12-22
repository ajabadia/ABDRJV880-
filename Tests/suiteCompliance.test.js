import { describe, it, expect } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';

const ROOT = path.resolve(import.meta.dirname, '..');

function walk(dir, exts) {
  const out = [];
  if (!fs.existsSync(dir)) return out;
  for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
    if (['node_modules', 'dist', 'build', 'build-dry', 'build_wasm'].includes(e.name)) continue;
    const fp = path.join(dir, e.name);
    if (e.isDirectory()) out.push(...walk(fp, exts));
    else if (!/\.gen\.(js|h)$/.test(e.name) && exts.some((ext) => e.name.endsWith(ext))) out.push(fp);
  }
  return out;
}

describe('ABDRJV880 Suite Compliance', () => {
  it('enforces 0% JUCE across Source and CMake', () => {
    const files = walk(path.join(ROOT, 'Source'), ['.h', '.cpp']).concat([path.join(ROOT, 'dry/CMakeLists.txt')]);
    for (const f of files) {
      expect(fs.readFileSync(f, 'utf8')).not.toMatch(/juce::|JuceHeader|juce_add_plugin/i);
    }
  });

  it('enforces strict file line limits (C++ < 300, JS/CSS < 200, main.js < 150)', () => {
    for (const f of walk(path.join(ROOT, 'Source'), ['.h', '.cpp'])) {
      expect(fs.readFileSync(f, 'utf8').split(/\r?\n/).length, f).toBeLessThan(300);
    }
    for (const f of walk(path.join(ROOT, 'WebUI/src'), ['.js', '.css'])) {
      const n = fs.readFileSync(f, 'utf8').split(/\r?\n/).length;
      expect(n, f).toBeLessThan(f.endsWith('main.js') ? 150 : 200);
    }
  });

  it('enforces 0 color literals in standalone CSS', () => {
    for (const f of walk(path.join(ROOT, 'WebUI/src/styles'), ['.css'])) {
      const txt = fs.readFileSync(f, 'utf8');
      expect(txt).not.toMatch(/#[0-9a-fA-F]{3,8}\b|rgba?\(|hsla?\(/);
    }
  });

  it('includes boot splash, MidiMonitorModal, MultiBusFxRackModal, WorkspaceGate and 36 syx banks', () => {
    expect(fs.readFileSync(path.join(ROOT, 'WebUI/index.html'), 'utf8')).toContain('abd-boot-splash');
    const mainTxt = fs.readFileSync(path.join(ROOT, 'WebUI/src/main.js'), 'utf8');
    const toolsTxt = fs.readFileSync(path.join(ROOT, 'WebUI/src/ui/jv880ToolsModals.js'), 'utf8');
    const fxTxt = fs.readFileSync(path.join(ROOT, 'WebUI/src/ui/jv880FxRack.js'), 'utf8');
    expect(toolsTxt).toContain('MidiMonitorModal');
    expect(fxTxt).toContain('MultiBusFxRackModal');
    expect(mainTxt).toContain('ensureWorkspaceGate');
    const syxDir = path.join(ROOT, 'WebUI/public/banks/jv880');
    expect(fs.existsSync(path.join(syxDir, 'index.json'))).toBe(true);
    expect(fs.readdirSync(syxDir).filter((n) => n.toLowerCase().endsWith('.syx')).length).toBeGreaterThanOrEqual(36);
  });
});
