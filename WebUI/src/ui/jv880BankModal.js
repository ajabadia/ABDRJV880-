import '@abdsynths/shared/components/BankManager/unifiedBank.css';
import {
  UnifiedBankModal, createWorkspacePropertiesSaver, decodeAbdbankForRegistry, ensureWorkspaceGate,
} from '@abdsynths/shared/components/BankManager/index.js';
import { createWorkspaceStorageDriver } from '@abdsynths/shared/utils/BanksStorage/index.js';
import { encodeCoverToWebpDataUrl, scanWorkspace, storeCoverDataUrl } from '@abdsynths/bank-manager-workspace';
import { parseJv880SyxBuffer } from '@abdsynths/shared/components/SynthEngines/StructuredRompler/jv880SysexCodec.js';
import { t } from '../i18n/index.js';

export const JV880_SCOPE_MODELS = ['abdrjv880', 'abd-rjv880', 'roland-jv880', 'roland_jv880', 'abd-mcx0x'];
export const JV880_CATALOG = [
  { modelId: 'abdrjv880', modelName: 'ABDRJV880', brand: 'ABDSynths' },
  { modelId: 'roland-jv880', modelName: 'Roland JV-880 / SR-JV80', brand: 'Roland' },
  { modelId: 'abd-mcx0x', modelName: 'ABDMCX0X', brand: 'ABDSynths' },
];

const jv880Registry = {
  async decodeFile(bytes, hints) {
    const rel = String(hints?.relPath || '');
    if (/\.syx$/i.test(rel)) {
      const patches = parseJv880SyxBuffer(bytes);
      return { modelId: 'roland-jv880', confidence: patches.length ? 'high' : 'low', bankName: rel.split('/').pop() || 'JV-880 SysEx', author: 'Roland JV-880', presetCount: patches.length, formatId: 'roland_jv880_syx' };
    }
    return decodeAbdbankForRegistry(bytes, hints, 'abdrjv880', 'JV-880');
  },
};

export function openJv880UnifiedBankModal({ bridge, locale = 'es', onClose } = {}) {
  const storageDriver = createWorkspaceStorageDriver({});
  let modal = null;
  let workspaceRoot = '';
  let mountedBankRel = '';
  const buildBuiltIns = () => [{
    relPath: 'builtin:jv880_factory', id: 'jv880-factory', name: 'Roland JV-880 Factory (64 Patches)',
    bankName: 'Roland JV-880 Factory (64 Patches)', brand: 'Roland / ABDSynths', modelId: 'abdrjv880', modelName: 'ABDRJV880',
    kind: 'Banks', origin: 'factory', author: 'Roland JV-880', presetCount: 64,
    presets: (bridge?.getFactoryPresetMeta?.() || []).map((p, idx) => ({ index: idx, programIndex: p.index ?? idx, name: p.name || `Patch ${idx + 1}`, category: 'JV-880' })),
  }];

  const refreshWorkspace = async () => {
    let cfg = await storageDriver.getConfig?.().catch(() => null);
    if (!cfg?.configured || !cfg?.banksRootDir || cfg?.exists === false) {
      cfg = await ensureWorkspaceGate({ storageDriver, locale, synthName: 'ABDRJV880', onProvision: () => bridge?.rpc?.('bootstrapWorkspace', {}) });
      if (cfg?.configured !== true) return;
    }
    workspaceRoot = String(cfg?.banksRootDir || '').replace(/\\/g, '/').replace(/\/+$/, '');
    const result = await scanWorkspace({ driver: storageDriver, registry: jv880Registry, scopeModels: JV880_SCOPE_MODELS, modelCatalog: JV880_CATALOG }).catch(() => ({ banks: [] }));
    const wsBanks = Array.isArray(result?.banks) ? result.banks : [];
    modal?.setWorkspaceData({ banks: wsBanks, builtInBanks: buildBuiltIns() });
  };

  modal = new UnifiedBankModal({
    modelId: 'abdrjv880', locale, badge: 'JV-880', title: t('modals.bankTitle'),
    size: 'xl', mode: 'modal', closedby: 'any', closeLabel: t('modals.close'),
    scopeModels: JV880_SCOPE_MODELS, modelCatalog: JV880_CATALOG, builtInBanks: buildBuiltIns(), banks: [],
    onRefresh: async () => refreshWorkspace(),
    ...createWorkspacePropertiesSaver({ storageDriver, defaultModelId: 'abdrjv880', encodeCover: encodeCoverToWebpDataUrl, storeCoverDataUrl, onSaved: refreshWorkspace }),
    getBankPresets: async (bank) => {
      if (Array.isArray(bank?.presets) && bank.presets.length) return bank.presets;
      if (Array.isArray(bank?.presetNames) && bank.presetNames.length) {
        return bank.presetNames.map((name, idx) => ({ index: idx, programIndex: idx, name: String(name || `Tone ${idx + 1}`), category: 'JV-880' }));
      }
      return bank?.isBuiltIn ? buildBuiltIns()[0].presets : [];
    },
    onLoadSlot: async (slot, slotIdx, bank) => {
      if (!slot) return false;
      if (slot.stateObj) { bridge?.setEngineStateJson?.(JSON.stringify(slot.stateObj)); bridge?.setPresetName?.(slot.name); return true; }
      const rel = String(bank?.relPath || '');
      if (bank && !bank.isBuiltIn && rel && !rel.startsWith('builtin:') && !/\.syx$/i.test(rel) && mountedBankRel !== rel && workspaceRoot) {
        await bridge?.rpc?.('mountBankFromFile', { filePath: `${workspaceRoot}/${rel.replace(/\\/g, '/').replace(/^\/+/, '')}` }).catch(() => {});
        mountedBankRel = rel;
        await bridge?.refreshNativePresets?.().catch(() => {});
      }
      const idx = Number.isFinite(Number(slot?.programIndex)) ? Number(slot.programIndex) : Number(slot?.index ?? slotIdx);
      if (Number.isFinite(idx)) { await bridge?.loadFactoryPreset?.(idx); return true; }
      return false;
    },
    onClose,
  });
  modal.open();
  void refreshWorkspace();
  return modal;
}
