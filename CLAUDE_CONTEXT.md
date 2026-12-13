# SEMA — Contexto Completo del Proyecto
**Actualizado:** 2026-12-11 | **Firmware:** v1.115.0 | **Repos:** AlessandroKlein/SEMA + AlessandroKlein/Docs

---

## 1. Qué es SEMA (una línea)

**SEMA (Sistema de Estación Meteorológica Autónoma)** — firmware C/C++ para ESP32 (PlatformIO + Arduino) que construye estaciones meteorológicas/ambientales modulares: el hardware define capacidades, una **web local configura todo** (sensores, buses, pines, alarmas, publicadores, calibración) sin recompilar.

> Principio: **simple por fuera, modular por dentro.**

---

## 2. Estado Actual

| Ítem | Valor |
|------|-------|
| **Versión firmware** | v1.115.0 (en `include/core/Version.hpp` + `platformio.ini`) |
| **HW version** | rev0 |
| **Config schema** | 1 |
| **Protocol version** | 1 |
| **Último release** | v1.114.1 (96 releases totales) |
| **ESP32-Base** | v0.10.0 (commit a0f9efb, tag v0.10.0) |

### Lo implementado (core completo)
- **Core modular**: SemaCore, ModuleRegistry, EventBus tipado, ConfigManager (schema=1, transaccional), Storage (NVS + LittleFS), Scheduler, CapabilityManager, Watchdog, HealthMonitor, PowerManager
- **17 sensores, 5 interfaces**: I²C (BME280, BMP280, SHT40, SHT31, AHT20, BH1750, VEML6075, SCD30, SGP30, AS3935, ADS1115), 1-Wire (DS18B20 multi), ADC (batería, CO, SOLAR), PCNT (lluvia/viento), UART (PMS5003)
- **Flujo datos**: MEDIR → VALIDAR → PROCESAR → ALMACENAR → PUBLICAR
- **Derivadas**: punto de rocío, índice de calor, presión de vapor, humedad absoluta
- **API REST** `/api/v1/*`: status, health, system, config (GET/PUT), sensors, history, alarms, events, capabilities, network, energy, diagnostics, backup, restart, OTA
- **Dashboard web** en `/` + **WebSocket** `/ws` (puerto 81) — sin Gridstack desde v1.114.0
- **Eventos/alarmas persistentes** (LittleFS, rotación) + reglas y calibración configurables (hot reload)
- **Auth**: `api_key` (web local) + `server_key` (Servidor Central)
- **NTP/RTC** (epoch UTC), **Board Profile** (pines fijos PCB), **OTA con rollback** (A/B), **mDNS**, **reconexión WiFi** backoff, **deep sleep + wake por lluvia**, **backup/restore**, **diagnóstico enriquecido**

---

## 3. Hardware Soportado (8 envs activos)

| Env | Board | Flash | Ethernet | Pines | Uso |
|-----|-------|-------|----------|-------|-----|
| `esp32doit-devkit-v1` | ESP32-WROOM clásico | 4 MB | LAN8720A nativa (RMII) | Configurables | Dev principal |
| `esp32-s3-devkitc-1` | ESP32-S3 | 8 MB | W5500 SPI | Configurables | High-end |
| `esp32-c6-devkitc-1` | ESP32-C6 (RISC-V) | 8 MB | — (off) | Configurables | Esclavo mesh/802.15.4 |
| `esp32-c3-devkitm-1` | ESP32-C3 (RISC-V) | 4 MB | — (off) | Configurables | Esclavo ESP-NOW (web off) |
| `esp32-s2-saola-1` | ESP32-S2 (Xtensa 1-core) | 4 MB | — (off) | Configurables | Esclavo ESP-NOW (web off) |
| `esp32-wroom-32u` | ESP32-WROOM-32U | 16 MB | LAN8720A nativa | **Fijos** (PCB) | Producción |
| `esp32-wroom-32u-32mb` | ESP32-WROOM-32U | 32 MB | LAN8720A nativa | **Fijos** (PCB) | Producción |
| `esp32-wroom-w5500` | ESP32 clásico + W5500 | 4 MB | W5500 SPI | Configurables | PCB custom W5500 |

**Memorias:** 4/8/16/32 MB (partitions_*.csv correspondientes)
**Identidades OTA:** `esp32-wroom-4mb`, `esp32-s3-8mb`, `esp32-c6-8mb`, `esp32-c3-4mb`, `esp32-s2-4mb`, `esp32-wroom32u-16mb`, `esp32-wroom32u-32mb`, `esp32-wroom-w5500`

### Selector PHY Ethernet (v1.112.0+)
- `-D SEMA_ETH_PHY_LAN8720A=1` → PHY nativa RMII
- `-D SEMA_ETH_PHY_W5500=1` → W5500 SPI (pines `SEMA_ETH_SPI_*`)
- El flag **gana** sobre el default de board

---

## 4. Dos Variantes del Firmware

| Variante | Build Flag | Qué es |
|----------|------------|--------|
| **Modular** (default) | `SEMA_PINS_FROM_FILE=0` | Usuario configura pines/buses/sensores desde la web |
| **PCB fijo** (producción) | `SEMA_PINS_FROM_FILE=1` | Pines fijos en `HwProfile.hpp`; no configurables por web |

> **Regla:** toda feature debe funcionar en **ambas variantes**. Lo específico se expone detrás de flag `-D SEMA_USE_*=0/1`.

---

## 5. Arquitectura de Código

```
include/
  core/
    Version.hpp           # Versiones (fuente de verdad + platformio.ini)
    SemaGlue.hpp          # Hooks de dominio para ESP32-Base
    BoardProfile.hpp      # Perfil hardware (pins_from_file vs web)
    sensors/              # 17 sensores (.hpp)
    derived/              # DerivedCalculator, DerivedEngine, Forecast
    publishers/           # WeatherPublishers
    alarms/, storage/, prediction/, etc.
  hw/
    HwProfile.hpp         # ÚNICA fuente de verdad hardware (board, features, pines)
src/
  main.cpp                # Minimal: registerDomainHooks() + SemaCore::setup/loop
  core/
    SemaGlue.cpp          # Implementa hooks: sensores, derivadas, forecast, web endpoints
    sensors/*.cpp         # Implementaciones sensores
    derived/*.cpp
    prediction/*.cpp
```

### ESP32-Base (librería separada: `AlessandroKlein/ESP32-Base`)
- Genérica: WiFi/Ethernet/pines/web/NVS/runtime **sin lo meteorológico**
- SEMA la consume por `lib_deps = ../ESP32-Base#v0.10.0`
- 14 hooks en `SemaGlue.cpp` (`createSensor`, `registerDefaultSensors`, `derivedConfigure`, `computeDerived`, `forecastAddSample`, `domainInit`, `sensorCatalogJson`, `measurementLabelsJson`, `sensorsJson`, `forecastJson`, `windNorthJson`, `windResistorsJson`, `registerDefaultRules`, `registerDefaultCalibrations`)

---

## 6. Flujo Obligatorio por Cambio de Código

```text
1. pio run -e esp32doit-devkit-v1        # compilar → SUCCESS
2. Bump MINOR (feat) / PATCH (fix) en include/core/Version.hpp + platformio.ini
3. CHANGELOG.md (nueva entrada Keep a Changelog)
4. docs/MEJORAS.md + docs/IMPLEMENTACION.md (cabecera Versión)
5. (si aplica) docs/GUIA.md
6. Get-FileHash firmware.bin → firmware_manifest.json (SHA-256 real)
7. git add -A && git commit (Conventional Commits en inglés)
8. git tag -a vX.Y.Z -m "..." && git push origin main --tags
9. gh release create vX.Y.Z --repo AlessandroKlein/SEMA --notes-file <tmp.md> firmware.bin
10. Actualizar repo Docs (python -m mkdocs build → SUCCESS → push)
```

- **Docs-only no genera release** (ver `docs/VERSIONADO.md`)
- Tag semver con `v` minúscula: `v1.115.0`

---

## 7. Pendientes Reales (resumen de `docs/PENDIENTES.md`)

### Parciales (🔄 en curso)
| Ítem | Qué falta |
|------|-----------|
| Sistema de módulos | Módulos reales (instalación/desinstalación/permisos) |
| Medición energética | Consumo/corriente (hoy solo batería ADC) |
| Diagnóstico | Por sensor más profundo |
| Seguridad | TLS/HTTPS, OTA firmado, RBAC completo |
| Energía | MPPT/carga panel solar |

### Hardware pendiente (requieren módulo físico)
- **Fase 3:** Expansores MCP23017, 74HC595, 74HC165, ADS1115
- **Fase 4:** Rayos (AS3935), radiación solar (ADC)
- **Fase 5:** CO (MQ-7/MICS-5524)
- **Fase 6:** RS485/Modbus RTU, CAN (TWAI)
- **Fase 7:** LoRa, Zigbee, Ethernet
- **Fase 8:** Gestión panel solar (MPPT)

### Pendiente crítico del usuario
- **Ethernet W5500 en WROOM32U:** PCB real usa W5500 en VSPI (18/19/23, CS=5) compartiendo bus con SD (CS=4) y LoRa; perfil PCB aún define LAN8720A. Falta ajustar a flag `SEMA_ETH_PHY_W5500`. Ver `docs/PCB-V1-CORRECCIONES.md` §8.

### Roadmap domótica (ESP32-Base)
| Fase | Alcance | Estado |
|------|---------|--------|
| 0a | GPIO/PWM (MCP23S17, PCA9685, PCF8574/8575) | ✅ |
| 0b | UART/SPI/mux/ADC (SC16IS752, MAX14830, SC18IS602B, TCA9548A, ADS1115) | ✅ (MAX14830 diferido) |
| 1 | Modbus TCP + BACnet/IP + transceivers RS-485/CAN | ✅ (v0.6.0/v0.7.0) |
| 2 | Mesh ESP-NOW maestro/esclavo (C3/S2/S3; offload web/Eth) | ✅ (v0.8.0/v0.9.0) |
| 3 | Coordinador + modelo árbol (Casa→Habitación→Dispositivo→Capacidad) | ⬜ |
| 4 | Esclavos radio C6/H2 (Zigbee/Thread/Matter) + válvulas BLE | ⬜ |

---

## 8. Archivos Clave de Referencia

| Archivo | Qué contiene |
|---------|--------------|
| `AGENTS.md` | Memoria de arranque completa (equipo multi-agente, hardware, reglas, flujo) |
| `docs/CONTINUACION.md` | Estado actual + cómo continuar (leer siempre primero) |
| `docs/PENDIENTES.md` | Pendientes reales verificados contra código |
| `docs/REGLAS-DE-TRABAJO.md` | Reglas obligatorias (este archivo manda sobre todo) |
| `docs/VERSIONADO.md` | Flujo de versionado SemVer + release |
| `docs/DUDAS-Y-DECISIONES.md` | Decisiones D-0001…D-0060 (resuelven Q-0001…Q-0020) |
| `docs/MEJORAS.md` | DoD (§103) + roadmap por fases |
| `docs/IMPLEMENTACION.md` | Detalle técnico de implementaciones |
| `docs/GUIA.md` | Guía de inicio (concepto, hardware, config, API, código) |
| `docs/FUTURO.md` | Ideas opcionales/backlog |
| `include/hw/HwProfile.hpp` | **Única fuente de verdad hardware** |
| `platformio.ini` | 8 envs, build_flags, versiones inyectadas por `-D` |
| `src/core/SemaGlue.cpp` | Hooks de dominio (14) — todo lo específico de SEMA |

---

## 9. Comandos Útiles

```bash
# Compilar (validación rápida)
pio run -e esp32doit-devkit-v1

# Ver tamaño firmware
pio run -e esp32doit-devkit-v1 -t size

# Limpiar build
pio run -e esp32doit-devkit-v1 -t clean

# Tests (si existen)
pio test -e esp32doit-devkit-v1

# SHA-256 del binario (PowerShell)
Get-FileHash .pio/build/esp32doit-devkit-v1/firmware.bin -Algorithm SHA256

# Ver releases
gh release list --repo AlessandroKlein/SEMA --limit 10

# Build docs (en repo Docs)
cd /path/to/Docs && python -m mkdocs build
```

---

## 10. Decisiones Críticas Registradas

| Decisión | Archivo | Resumen |
|----------|---------|---------|
| D-0046 | `CONTINUACION.md` | Config en LittleFS `/config.json` (no NVS) |
| D-0042 | `DUDAS-Y-DECISIONES.md` | SensorFactory catálogo configurable |
| D-0044 | | Derivadas: rocío, calor, vapor, humedad absoluta |
| D-0019 | | Watchdog |
| D-0020 | | HealthMonitor |
| D-0054 | | PowerManager |
| GPL v2 | `PENDIENTES.md` §2.5 | BACnet/IP stack `bacnet-stack` GPL v2 ACEPTADO por usuario (2026-11-15) |
| Compat dual | `AGENTS.md` §4.2 | PCB ↔ modular con flags, nunca hardcodear a una variante |

---

## 11. Reglas de Oro (de REGLAS-DE-TRABAJO.md)

1. **Compilar y validar** antes de cualquier entrega (`pio run` → SUCCESS)
2. **No inventar** APIs/librerías/flags — verificar contra código real o docs oficiales
3. **No hardcodear secretos** — NVS o `.env`
4. **No refactorizar** código que no se toca (salvo cleanup < 10 líneas)
5. **Comentar el por qué**, no el qué; `// TODO:` / `// FIXME:` con fecha y autor
6. **Una clase por archivo** (`.hpp` en `include/`, `.cpp` en `src/`)
7. **Conventional Commits** en inglés; un commit por cambio lógico
8. **Release + wiki actualizados** = tarea terminada

---

## 12. Modo Pausa/Reanudación

| Usuario dice | Qué hace el orquestador |
|--------------|-------------------------|
| `pausa` / `pausá` | Detiene, guarda estado en `AGENTS.md`, `CONTINUACION.md`, `PENDIENTES.md` |
| `continuá` / `seguí` | Lee los 3 archivos y retoma sin re-explicar |

---

*Este archivo es memoria de trabajo. Actualízalo cuando cambie algo que un chat nuevo necesite saber.*