# SEMA v1.115.0 — Deep Sleep, OTA Signed, RBAC, Config Migration, Central Server Plugins

## 🚀 Major Features

### Deep Sleep
- Ciclo completo de deep sleep con wake-up por timer RTC y GPIO de pluviómetro (`energy.rainPin`)
- Integración automática en `SemaCore` con `PowerManager::sleep()`

### ConfigManager Migration
- `ConfigManager::migrate()` con manejo automático de versiones de schema
- API warning detallado en `/api/v1/config` cuando hay schema mismatch
- `update_channel` configurable en `/api/v1/update/check` (stable/beta/alpha)

### HistoryStore Multi-backend
- Backends: LittleFS, Flash (NVS partition), SD card
- Selección automática vía `storage.backend`
- `retention_days` funciona sin SD
- `prune()` programado cada hora

### Module System Real
- `SensorModule` y `PublishersModule` registrados en `ModuleRegistry`
- Ciclo de vida completo: install → configure → enable → start → loop → stop
- `version()` implementado en ambos

### Filtros de Señal
- `PcntSensor`: `debounceUs` configurable (default 1ms) para pluviómetro/anemómetro
- `AdcSensor`: `samples` (default 16) + moving average opcional via `filterConfig` JSON
- `filterConfig` extensible: `{"type":"moving_average","window":5}`

### Auto-backup OTA
- Antes de OTA: copia `/history.jsonl` y `/history.jsonl.agg` de LittleFS → SD
- Protege histórico si el backend no es SD

### Seguridad Avanzada
- **RBAC API**: roles `viewer` (GET), `operator` (GET+config no crítica), `admin` (completo), `central_server`
- Configurable vía `security.roles` JSON
- **OTA Firmado**: verificación ECDSA/P-256 (`X-Signature` header + `security.otaPubKey` PEM) además de SHA-256

### Dashboard Apple-style Redesign
- Dark OLED (`#0b0e14`), acento teal (`#00d4aa`), tipografía SF Mono / system-ui
- Espaciado sistemático 4/8/12/16/24px, grid responsivo 12-cols
- Tema dark/light persistente, motion-safe animations

### Pin Config Access Fix
- `pinsLocked()` permite edición de pines cuando WiFi deshabilitado o en modo AP
- Solo bloquea en modo STA operando

## 📚 Central Server Integration
- **Documentación completa**: `docs/CENTRAL-SERVER-INTEGRATION.md`
  - Contrato HTTP/MQTT, autenticación, formatos de datos
- **Plugin System**: `central-plugins/` con SDK
  - `weather-alerts`: alertas temp/viento/lluvia/batería con cooldown
  - `station-monitor`: online/offline, RSSI, heap, firmware + health checks
- **central_sdk**: Plugin base, EventBus, config_field, JSON Schema validator

## 🔧 Other Changes
- Version unificada v1.115.0 en `Version.hpp`, `platformio.ini`, `firmware_manifest.json`, `CHANGELOG.md`
- Build verificado: RAM 21%, Flash 91.9%
- ESP32-Base actualizado a v0.12.0

## 📦 Binarios
| Chip | Flash | Firmware | SHA256 |
|------|-------|----------|--------|
| ESP32 | 4MB | sema_1.115.0_esp32-wroom-4mb.bin | `c214eb04462013972a588fd986a0de488f67d9bf0794b877177a2f9529a626dc` |

## ⬆️ Actualización OTA
```bash
# Con verificación de firma (requiere otaPubKey configurado)
curl -X POST -H "X-API-Key: <admin_key>" \
  -H "X-SHA256: c214eb04462013972a588fd986a0de488f67d9bf0794b877177a2f9529a626dc" \
  -H "X-Signature: <base64_ecdsa_signature>" \
  -F "file=@sema_1.115.0_esp32-wroom-4mb.bin" \
  http://<device>/api/v1/ota
```

## 🔗 Enlaces
- Documentación: https://github.com/AlessandroKlein/Docs
- Servidor Central: https://github.com/AlessandroKlein/Webs
- Librería base: https://github.com/AlessandroKlein/ESP32-Base