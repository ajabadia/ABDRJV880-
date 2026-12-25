import { describe, it, expect } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';
import { runStandaloneSynthCertification } from '@abdsynths/shared/standalone-host/certification';
import manifest from '../synth.manifest.json';
import { createJv880Bridge } from '../WebUI/src/bridge/jv880Bridge.js';
import { mountStandaloneJv880 } from '../WebUI/src/main.js';

const ROOT = path.resolve(import.meta.dirname, '..');

runStandaloneSynthCertification({
  synthRoot: ROOT,
  manifest,
  createBridge: createJv880Bridge,
  mountApp: mountStandaloneJv880,
  sampleParamKey: 'p1.cutoffHz',
  sampleParamValue: 2400,
  expectedMinParams: 25,
  requireWasmBinary: true,
});

describe('ABDRJV880 Domain Compliance', () => {
  it('enforces 0 color literals in standalone CSS', () => {
    const cssDir = path.join(ROOT, 'WebUI', 'src', 'styles');
    for (const name of fs.readdirSync(cssDir)) {
      if (!name.endsWith('.css')) continue;
      expect(fs.readFileSync(path.join(cssDir, name), 'utf8')).not.toMatch(/#[0-9a-fA-F]{3,8}\b|rgba?\(|hsla?\(/);
    }
  });

  it('includes boot splash, MultiBusFxRackModal and 36 syx banks', () => {
    expect(fs.readFileSync(path.join(ROOT, 'WebUI/index.html'), 'utf8')).toContain('abd-boot-splash');
    expect(fs.readFileSync(path.join(ROOT, 'WebUI/src/ui/jv880FxRack.js'), 'utf8')).toContain('MultiBusFxRackModal');
    const syxDir = path.join(ROOT, 'WebUI/public/banks/jv880');
    expect(fs.existsSync(path.join(syxDir, 'index.json'))).toBe(true);
    expect(fs.readdirSync(syxDir).filter((n) => n.toLowerCase().endsWith('.syx')).length).toBeGreaterThanOrEqual(36);
  });
});
