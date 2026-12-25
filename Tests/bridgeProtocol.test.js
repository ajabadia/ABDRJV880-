import { describe, expect, it } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';

// Keeps WebUI/contracts/bridge-protocol.json in lockstep with the RPC dispatch in C++.
const ROOT = path.resolve(__dirname, '..');
const protocol = JSON.parse(fs.readFileSync(path.join(ROOT, 'WebUI', 'contracts', 'bridge-protocol.json'), 'utf8'));
const rpcCppLocal = fs.readFileSync(path.join(ROOT, 'Source', 'Plugin', 'Jv880PluginRpc.cpp'), 'utf8');
const sharedRpcPath = path.resolve(ROOT, '..', 'ABDShared', 'Code', 'PluginWrapper', 'StandaloneSynthRpc.h');
const rpcCpp = rpcCppLocal.includes('StandaloneSynthRpc.h') && fs.existsSync(sharedRpcPath)
  ? `${rpcCppLocal}\n${fs.readFileSync(sharedRpcPath, 'utf8')}`
  : rpcCppLocal;
const implemented = new Set([...rpcCpp.matchAll(/method == "([A-Za-z]+)"/g)].map((m) => m[1]));

describe('bridge-protocol.json contract', () => {
  it('declares protocolVersion and a duplicate-free method list', () => {
    expect(protocol.schema).toBe('abd.bridgeProtocol.v1');
    expect(protocol.protocolVersion).toMatch(/^\d+\.\d+\.\d+$/);
    expect(new Set(protocol.rpcMethods).size).toBe(protocol.rpcMethods.length);
  });

  it('every declared method is dispatched in C++', () => {
    expect(protocol.rpcMethods.filter((m) => !implemented.has(m))).toEqual([]);
  });

  it('includes the canonical *Json contract and reports unknown_method', () => {
    for (const m of ['getStateJson', 'setStateJson', 'getTelemetryJson', 'getFactoryPresets', 'getBankStatus', 'loadFactoryPreset']) {
      expect(protocol.rpcMethods).toContain(m);
    }
    expect(rpcCpp).toContain('unknown_method');
  });
});
