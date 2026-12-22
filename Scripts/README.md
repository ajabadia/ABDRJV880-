# Scripts — ABDRJV880

Aquí viven los scripts de construcción y sincronización de contratos del sintetizador ABDRJV880.

## Scripts recomendados (pendientes de crear)

| Script | Propósito |
|--------|-----------|
| `sync_jv880_contracts.mjs` | Sincroniza contratos CDD v2.0 entre `Source/State/parameters_schema.json`, `Source/Generated/ParameterRegistry.gen.h` y `WebUI/src/contracts/registry.gen.js` |
| `build_jv880_bank.py` | Construye el banco de fábrica `.abdbank` para el JV-880 |

## Uso del registro de parámetros

```bash
node ../ABDShared/Scripts/registry/cli.mjs \
  --input Source/State/parameters_schema.json \
  --cpp Source/Generated/ParameterRegistry.gen.h \
  --js WebUI/src/contracts/registry.gen.js \
  --namespace ABDRJV880::Registry \
  --check
```
