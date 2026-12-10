# SEMA — Contexto Completo del Proyecto

> **Última actualización:** 2026-12-10 | **Versión firmware:** 1.104.0 | **Repositorio:** `AlessandroKlein/SEMA` | **Docs:** `AlessandroKlein/Docs`

---

## 1. Qué es SEMA

**SEMA** (Sistema de Estación Meteorológica Autónoma) es una plataforma **modular** para construir estaciones meteorológicas y ambientales basadas en **ESP32**.

> **Principio fundamental:** **El hardware define las capacidades. La configuración web define cómo se utilizan.**

El usuario no toca el firmware para cambiar: sensores instalados, modelo, GPIO, bus, dirección I²C, canal ADC, unidades, calibración, intervalos, filtros, alarmas, almacenamiento, comunicaciones, módulos habilitados. Todo se configura desde la **interfaz web local**.

---

## 2. Arquitectura General

```
                          SERVIDOR CENTRAL (opcional)
                                 │
                    HTTPS / MQTT / API / etc.
                                 │
               ┌─────────────────┼─────────────────┐
               │                 │                 │
            SEMA #1           SEMA #2           SEMA #N
               │                 │                 │
        ┌──────┴──────┐   ┌──────┴──────┐   ┌──────┴──────┐
        │             │   │             │   │             │
     Sensores      Buses Sensores     Buses Sensores    Buses
```

- Cada estación funciona **independientemente** (offline-first).
- Si el servidor central desaparece, la estación sigue adquiriendo y almacenando datos.

---

## 3. Separación de 4 Niveles (Obligatoria)

| Nivel | Concepto | Ejemplo |
|-------|----------|---------|
| **Hardware disponible** | Lo que el firmware soporta | ESP32, I²C, SPI, UART, ADC, CAN, LoRa, Zigbee, Ethernet, SD, 74HC595, MCP23017, ADS1115 |
| **Hardware instalado** | Lo que físicamente existe en una estación | ESP32-S3, I²C→BME280+BH1750, SPI→AS3935, UART→PMS5003, RS485→Sensor Modbus, LoRa→SX1276 |
| **Sensores habilitados** | Lo que el usuario decide usar | Temperatura ✓, Humedad ✓, Presión ✓, CO₂ ✓, UV ✗, PM2.5 ✗, Rayos ✓, Radiación solar ✓ |
| **Funciones** | Lógica que usa las mediciones | Temperatura→Histórico, Temperatura+Humedad→Punto de rocío, Radiación→Energía solar, Batería+Panel→Estado energético |

> **Regla:** Estos niveles **no se mezclan**. La lógica funcional no depende del modelo físico del sensor.

---

## 4. Catálogo de Sensores Soportados (17 tipos, 5 interfaces)

| Interfaz | Sensores | Magnitudes |
|----------|----------|------------|
| **I²C** | BME280, BMP280, SHT40, SHT31, AHT20, BH1750, VEML6075, SCD30, SGP30, AS3935, ADS1115 | Temp, Hum, Pres, Lux, UV, CO₂, eCO₂/TVOC, Rayos, ADC ext. |
| **1-Wire** | DS18B20 (multi-dispositivo, auto-detección) | Temperatura |
| **ADC** | Genérico (batería, CO, SOLAR/piranómetro) | Tensión, CO, Radiación solar (W/m²) |
| **PCNT** | Genérico (lluvia/viento por pulsos) | Pulsos → mm, m/s |
| **UART** | PMS5003 | PM1.0, PM2.5, PM10 |
| **RS485/Modbus** | Perfiles configurables | Según sensor (suelo, pH, EC, etc.) |
| **CAN** | TWAI (CAN 2.0) | Tramas CAN |
| **LoRa** | SX1262 | Paquetes LoRa |
| **Zigbee** | RF-BM-2652P2 (CC2652P2, ZNP por UART) | Red Zigbee |

---

## 5. Estructura del Repositorio

```
SEMA/
├── include/
│   ├── core/                 ← Interfaces y cabeceras del Core
│   │   ├── SemaCore.hpp      ← Orquestador principal
│   │   ├── ConfigManager.hpp ← Configuración transaccional (schema=1)
│   │   ├── EventBus.hpp      ← Bus de eventos tipado
│   │   ├── Measurement.hpp   ← Modelo canónico de medición
│   │   ├── Capability.hpp    ← Capacidades de la placa (bitmask)
│   │   ├── PowerManager.hpp  ← Energía (perfiles, deep sleep, wake)
│   │   ├── Watchdog.hpp      ← Task watchdog jerárquico
│   │   ├── HealthMonitor.hpp ← Estado de salud agregado
│   │   ├── Module.hpp        ← Contrato de módulo (ciclo de vida)
│   │   ├── ModuleRegistry.hpp← Registro de módulos
│   │   ├── Version.hpp       ← Versiones (FW, HW, schema, protocolo)
│   │   ├── sensors/          ← Sensor.hpp, SensorManager, SensorFactory, drivers
│   │   ├── alarms/           ← RuleEngine, reglas
│   │   ├── events/           ← EventLog (persistente en LittleFS)
│   │   ├── publishers/       ← PublisherManager, HTTP, MQTT
│   │   ├── network/          ← WiFiManager
│   │   ├── storage/          ← KeyValueStore, NvsStore, HistoryStore
│   │   ├── web/              ← HttpServer (REST + dashboard + WebSocket)
│   │   └── derived/          ← DerivedEngine, DerivedCalculator
│   └── hw/
│       └── HwProfile.hpp     ← Perfil de hardware (compile-time, build_flags)
├── src/
│   ├── main.cpp              ← Mínimo: setup() y loop() arrancan SemaCore
│   └── core/                 ← Implementaciones (espejo de include/)
├── docs/                     ← Documentación del proyecto
│   ├── REGLAS-DE-TRABAJO.md  ← Reglas obligatorias para el agente IA
│   ├── ESTANDAR-DOCUMENTACION.md ← Estándar de wiki y docs
│   ├── VERSIONADO.md         ← Convención SemVer + tags
│   ├── IMPLEMENTACION.md     ← Arquitectura e implementación técnica
│   ├── DUDAS-Y-DECISIONES.md ← ADR (D-0001…D-0060)
│   ├── MEJORAS.md            ← Roadmap + Definition of Done
│   ├── FUTURO.md             ← Ideas opcionales (backlog)
│   ├── CONTINUACION.md       ← Estado actual + flujo para retomar
│   ├── GUIA.md               ← Guía de inicio (concepto, hardware, config, API, código)
│   ├── PENDIENTES.md         ← Pendientes reales tras corroboración
│   ├── PINES-POR-BOARD.md    ← Referencia de pines por board
│   ├── ETHERNET-Y-BUILDFLAGS.md ← Ethernet dual-chip + build_flags
│   └── Optimizacion web/     ← Assets web optimizados
├── partitions_4mb.csv        ← Tabla particiones 4 MB (OTA A/B + LittleFS)
├── partitions_8mb.csv        ← Tabla particiones 8 MB
├── partitions_16mb.csv       ← Tabla particiones 16 MB
├── platformio.ini            ← Build config (3 envs: WROOM, S3, WROOM32U + demo)
├── firmware_manifest.json    ← Versión + SHA-256 de binarios por board
├── CHANGELOG.md              ← Keep a Changelog (todas las versiones)
├── DESIGN-SYSTEM.md          ← Design System transversal (AlessandroKlein)
├── SECURITY.md               ← Seguridad
└── README.md                 ← Especificación completa (433 secciones)
```

---

## 6. Componentes Clave del Core

| Componente | Responsabilidad |
|------------|-----------------|
| `SemaCore` | Inicializa y conecta todos los servicios; conduce el bucle principal |
| `ConfigManager` | Carga/valida/guarda configuración (NVS, transaccional con rollback) |
| `SensorManager` | Registra sensores, lee todos, aplica calibración por canal |
| `SensorFactory` | Crea driver según `model` (catálogo configurable D-0042) |
| `EventBus` | Publica/suscribe eventos tipados (Sensor, Rain, Lightning, Battery, Alarm, System, Wake, Sleep) |
| `RuleEngine` | Evalúa reglas (>, <, >=, <=) y dispara alarmas |
| `EventLog` | Persiste eventos en LittleFS (JSONL, rotación) |
| `HistoryStore` | Persiste mediciones en LittleFS (JSONL, retención por niveles) |
| `PublisherManager` | Envía mediciones (HTTP webhook, MQTT) — no bloquea adquisición |
| `HttpServer` | REST `/api/v1/*` + dashboard `/` + WebSocket `/ws` (puerto 81) |
| `WiFiManager` | WiFi STA/AP, mDNS, reconexión con backoff exponencial |
| `PowerManager` | Perfiles energéticos, deep sleep, wake por RTC/GPIO/lluvia |
| `Watchdog` | Jerárquico: sistema + por tarea (reinicia si loop se bloquea) |
| `HealthMonitor` | Estado agregado (HEALTHY/DEGRADED/ERROR) + métricas por tarea |
| `CapabilityManager` | Bitmask de capacidades (WiFi, ADC, PCNT, CAN, etc.) — se consulta antes de mostrar/ejecutar |
| `ModuleRegistry` | Descubre, registra y conduce ciclo de vida de módulos |
| `DerivedCalculator` | Magnitudes derivadas: punto de rocío, índice de calor, QNH, VPD, AQI, etc. |

---

## 7. Flujo de Datos (cada 10 s por defecto)

```
MEDIR → VALIDAR → PROCESAR → ALMACENAR → PUBLICAR
   │         │          │           │          │
   ▼         ▼          ▼           ▼          ▼
SensorManager  Calibración  DerivedEngine  HistoryStore  PublisherManager
                   (gain/offset/    (rocío,        (LittleFS/    (HTTP/MQTT +
                    rango)         calor, QNH,      SD)            WebSocket)
                                              ↓
                                        RuleEngine
                                           ↓
                                      EventLog (Alarm)
```

- **Quality Flags** en cada medición: `VALID`, `INVALID`, `STALE`, `TIMEOUT`, `OUT_OF_RANGE`, `CALIBRATION_ERROR`, `COMMUNICATION_ERROR`, `SENSOR_DISCONNECTED`.

---

## 8. Modelo Canónico de Medición (D-0044)

```cpp
struct Measurement {
  String stationId;        // identidad de la estación
  String sensorId;         // id lógico (p.ej. "TEMP_EXT")
  String channelId;        // canal lógico (un sensor → varias magnitudes)
  String measurement;      // magnitud ("temperature", "humidity", "pressure", …)
  float value = 0.0f;
  String unit;             // unidad canónica ("degC", "percent", "hPa", …)
  Quality quality = Quality::Valid;
  uint32_t sequence = 0;   // secuencia monotónica por sensor
  uint32_t timestamp = 0;  // epoch seconds UTC (local con zona horaria)
};
```

JSON equivalente:
```json
{
  "station_id": "SEMA-001",
  "sensor_id": "TEMP_EXT",
  "channel_id": "1",
  "measurement": "temperature",
  "value": 24.7,
  "unit": "degC",
  "quality": "VALID",
  "sequence": 1234,
  "timestamp": 1790000000
}
```

---

## 9. Configuración (JSON schema_version = 1)

Secciones principales:

| Sección | Contenido |
|---------|-----------|
| `station` | `id`, `name` |
| `network` | `mode` (STA/AP), `ssid`, `password`, `hostname`, `mdns`, IP estática opcional |
| `system` | `timezone` (IANA), `ntpServer`, `logLevel`, `units` (metric/imperial), `lang` (es/en), `altitude`, `windNorthOffset`, `windDirectionPin`, `windRpull`, `windResistors[8]`, `dashboardLayout` |
| `storage` | `backend` (littlefs/flash/sd), `retentionDays`, `sdEnabled`, `sdCsPin` |
| `security` | `apiKey` (web local), `serverKey` (Servidor Central), `username`, `password`, `extraKeys` (JSON revocables) |
| `publishers` | `webhookUrl`, `mqttHost`, `mqttPort`, `mqttTopic`, `mqttUser`, `mqttPass` |
| `energy` | `rainPin` (GPIO pluviómetro para wake-up) |
| `sensors[]` | Catálogo configurable: `id`, `model`, `enabled`, `address` (I²C), `rom` (1-Wire), `sda/scl`, `bus` (0=nativo, ≠0=CS SC18IS602B), `uart` (0=nativo, ≠0=CS MAX14830), `uartPort`, `pin`, `rxPin/txPin`, `channel`, `unit`, `scale`, `offset` |
| `rules[]` | Alarmas: `name`, `sensorId`, `channelId`, `op` (gt/lt/ge/le), `value` |
| `calibrations[]` | Por canal: `sensorId`, `channelId`, `gain`, `offset`, `hasRange`, `min`, `max` |
| `gpio[]` | GPIO standalone: `id`, `pin`, `mode` (output/input/input_pullup/input_pulldown), `initial`, `expanderAddr` (MCP23017) |
| `shiftRegisters[]` | 74HC595/74HC165: `type`, `latchPin`, `pinModes[8]` |
| `mcp23s17` | MCP23S17 (SPI): `csPin`, `pinModes[16]` |
| `spiExpanders[]` | MAX14830 (UART) / SC18IS602B (I²C): `type`, `csPin` |
| `modbus` | RS485/Modbus RTU maestro |
| `can` | CAN/TWAI |
| `lora` | LoRa SX1262 |
| `zigbee` | Zigbee CC2652P2 |
| `ethernet` | LAN8720A (RMII) o W5500 (SPI) |
| `i2cSda/i2cScl` | Bus I²C compartido |

---

## 10. API REST `/api/v1`

| Método | Endpoint | Descripción | Auth |
|--------|----------|-------------|:----:|
| GET | `/status` | Nombre, firmware, uptime | — |
| GET | `/health` | Estado de salud (uptime, heap, WiFi, sensores) | — |
| GET | `/system` | Info del sistema (board, flash, versiones) | — |
| GET | `/config` | Configuración actual (JSON) | — |
| PUT | `/config` | Aplica nueva configuración (transaccional) | ✔ |
| GET | `/backup` | Respaldo (config + metadatos) | — |
| POST | `/backup` | Restaura un respaldo | ✔ |
| GET | `/sensors` | Catálogo + mediciones actuales | — |
| GET | `/history` | Histórico reciente (hasta 3000, `?series=aggregated`) | — |
| GET | `/alarms` | Solo eventos de alarma | — |
| GET | `/events` | Todos los eventos | — |
| GET | `/capabilities` | Capacidades de la placa | — |
| GET | `/network` | Modo, IP, RSSI | — |
| GET | `/energy` | Perfil energético y wake reason | — |
| GET | `/diagnostics` | Diagnóstico completo | — |
| POST | `/restart` | Reinicia el ESP32 | ✔ |
| POST | `/ota` | Actualiza firmware (multipart/form-data) | ✔ |
| GET | `/wifi/scan` | Escaneo WiFi | — |
| POST | `/wind/resistors` | Calibración veleta (8 resistencias) | ✔ |
| POST | `/wind/north` | Offset norte veleta | ✔ |
| POST | `/dashboard/layout` | Guarda layout Gridstack | ✔ |

**Autenticación:** Header `X-API-Key` con `api_key` (web local) **o** `server_key` (Servidor Central). Sin claves configuradas = abierto (primera configuración).

**WebSocket:** `/ws` (puerto 81) — difunde mediciones en tiempo real.

---

## 11. Perfiles de Hardware y Build Flags (`include/hw/HwProfile.hpp`)

Se selecciona **solo en compile-time** vía `build_flags` en `platformio.ini`:

| Board | `BOARD_*` | Flash | Ethernet | SPI | Pines fijos |
|-------|-----------|-------|----------|-----|-------------|
| ESP32 DOIT DevKit V1 | `BOARD_ESP32_WROOM` | 4 MB | LAN8720A (RMII nativo) | VSPI (14/12/15) | Configurables por web (`SEMA_PINS_FROM_FILE=0`) |
| ESP32-S3 DevKitC-1 | `BOARD_ESP32_S3` | 8 MB | W5500 (SPI, driver ESP-IDF) | FSPI (12/13/11) | Configurables por web |
| ESP32-WROOM-32U (PCB futura) | `BOARD_ESP32_WROOM32U` | 16 MB | LAN8720A (RMII nativo) | VSPI | **Fijos** (`SEMA_PINS_FROM_FILE=1`) |

**Features (se pueden desactivar para reducir firmware):**
```ini
-D SEMA_USE_ETHERNET=1
-D SEMA_USE_LORA=1
-D SEMA_USE_MODBUS=1
-D SEMA_MODBUS_ISOLATED=1   # TD501D485H (aislado) vs SN65HVD75DR
-D SEMA_USE_CAN=1
-D SEMA_USE_ZIGBEE=1
-D SEMA_USE_SHIFT=0         # Beta: 74HC595/74HC165 en cascada
-D SEMA_PINS_FROM_FILE=0    # 1 = pines fijos de HwProfile (PCB), 0 = configurables web
-D SEMA_DEMO=0              # Valores ficticios para probar web sin sensores
```

---

## 11bis. Implementación PCB Personalizada W5500 (v1.104.0)

### Nuevo Environment: `esp32-wroom-w5500`
Para la PCB personalizada del usuario con **ESP32 DevKit V1 4MB + W5500 SPI**, se agregó un nuevo environment en `platformio.ini`:

```ini
[env:esp32-wroom-w5500]
extends = env:base
board = esp32doit-devkit-v1
board_upload.flash_size = 4MB
board_build.partitions = partitions_4mb.csv
build_flags =
    -D BOARD_ESP32_WROOM_W5500
    -D SEMA_USE_ETHERNET=1
    -D SEMA_USE_LORA=0       ; Deshabilitado por defecto
    -D SEMA_USE_MODBUS=0     ; Deshabilitado por defecto
    -D SEMA_MODBUS_ISOLATED=1
    -D SEMA_USE_CAN=0        ; Deshabilitado por defecto
    -D SEMA_USE_ZIGBEE=0     ; Deshabilitado por defecto
    -D SEMA_PINS_FROM_FILE=0 ; Configurable por web (1 = pines fijos de HwProfile)
    -D SEMA_USE_SHIFT=0      ; Shift registers beta
    ; --- Sensores específicos PCB (activar/desactivar según hardware conectado) ---
    -D SEMA_USE_BME280=1
    -D SEMA_USE_BH1750=1
    -D SEMA_USE_AHT20=1
    -D SEMA_USE_DS18B20=1
    -D SEMA_USE_SHT40=0      ; No en PCB del usuario
    -D SEMA_USE_MQ7=1
    -D SEMA_USE_S12SD=1
    -D SEMA_USE_PMS5003=1
    -D SEMA_USE_WIND_SPEED=1
    -D SEMA_USE_WIND_DIR=1
    -D SEMA_USE_RAIN=1
    ; --- Publicadores servicios meteorológicos (activar según necesidad) ---
    -D SEMA_USE_WUNDERGROUND=0
    -D SEMA_USE_WINDY=0
    -D SEMA_USE_WEATHERCLOUD=0
    -D SEMA_USE_OPENWEATHERMAP=0
    -D SEMA_USE_THINGSPEAK=0
    -D SEMA_USE_BLYNK=0
    -D SEMA_USE_INFLUXDB=0
```

### Mapeo de Pines (PCB Usuario)

| Sensor | GPIO | Interfaz | Notas |
|--------|------|----------|-------|
| **I²C SDA/SCL** | 21/22 | I²C | BME280, BH1750, AHT20, CCS811-HDC1080 |
| **DS18B20** | 27 | 1-Wire | Pull-up 4.7kΩ a 3.3V |
| **MQ-7 (CO)** | 34 | ADC1_CH6 | Alimentado 5V, divisor resistivo necesario |
| **S12SD (UV analógico)** | 35 | ADC1_CH7 | Alimentado 3.3V, escala configurable |
| **PMS5003 RX/TX** | 15/2 | UART | Divisor 10k/20k en RX, pull-up 10k en TX |
| **WH-SP-WS01 (vel. viento)** | 36 | PCNT (unidad 0) | Pull-up 10k a 3.3V |
| **WH-SP-WD (dir. viento)** | 26 | ADC2_CH9 | Pull-up 10k + 1µF a GND |
| **WH-SP-RG (pluviómetro)** | 25 | PCNT (unidad 1) | Pull-up 10k + 1µF a GND |
| **W5500 CS** | 15 | SPI (HSPI/SPI2_HOST) | Ethernet |
| **MicroSD CS** | 4 | SPI (VSPI compartido) | Opcional para histórico |
| **LoRa CS** | 5 | VSPI (Arduino SPI) | Opcional |

### Sensores Implementados (Feature Flags)

| Flag | Sensor | Modelo | Magnitudes | Estado por defecto |
|------|--------|--------|------------|-------------------|
| `SEMA_USE_BME280` | Temp/Hum/Pres | BME280 | temperature, humidity, pressure | ON |
| `SEMA_USE_BH1750` | Luz | BH1750 | lux | ON |
| `SEMA_USE_AHT20` | Temp/Hum auxiliar | AHT20 | temperature, humidity | ON |
| `SEMA_USE_DS18B20` | Temp suelo/agua | DS18B20 | temperature | ON |
| `SEMA_USE_MQ7` | CO | MQ-7 (ADC) | co (ppm) | ON |
| `SEMA_USE_S12SD` | UV analógico | S12SD/GUVA-S12SD | uv_index, uv_watts (mW/m²) | ON |
| `SEMA_USE_PMS5003` | Partículas | PMS5003 (UART) | pm1, pm25, pm10 (µg/m³) | ON |
| `SEMA_USE_WIND_SPEED` | Vel. viento | WH-SP-WS01 (PCNT) | speed (m/s) | ON |
| `SEMA_USE_WIND_DIR` | Dir. viento | WH-SP-WD (ADC) | direction (deg) | ON |
| `SEMA_USE_RAIN` | Pluviómetro | WH-SP-RG (PCNT) | rain (mm) | ON |

**Todos los sensores inician DESHABILITADOS** (`enabled: false` en config) por seguridad. Se habilitan desde la web según lo que esté físicamente conectado.

### Publicadores de Servicios Meteorológicos (Feature Flags)

| Flag | Servicio | API / Protocolo | Configuración JSON |
|------|----------|-----------------|-------------------|
| `SEMA_USE_WUNDERGROUND` | Weather Underground | HTTPS GET | `station_id`, `station_key` |
| `SEMA_USE_WINDY` | Windy Stations | HTTPS POST JSON | `api_key` |
| `SEMA_USE_WEATHERCLOUD` | Weathercloud | HTTP GET | `api_key` |
| `SEMA_USE_OPENWEATHERMAP` | OpenWeatherMap Stations API | HTTPS POST JSON | `api_key`, `station_id` |
| `SEMA_USE_THINGSPEAK` | ThingSpeak | HTTPS GET | `write_api_key`, `channel_id` |
| `SEMA_USE_BLYNK` | Blynk / Arduino IoT Cloud | HTTPS GET | `auth_token`, `device_id` |
| `SEMA_USE_INFLUXDB` | InfluxDB v1/v2 + Grafana | HTTP POST Line Protocol | `url`, `token`, `org`, `bucket` (v2) o `database` (v1) |

**Publicador Agregado (`WeatherAggregatedPublisher`)**:
- Acumula mediciones y envía payloads completos cada N segundos (default 300s)
- InfluxDB se envía inmediatamente (time-series)
- Configurable via `publishers.weatherAggregated` (JSON string)
- Incluye conversiones de unidades automáticas (C→F, hPa→inHg, m/s→mph, mm→in)

### Configuración Web
- **Sin restricción "solo modo AP"**: La configuración se puede modificar en modo STA y AP, siempre que el usuario esté autenticado (login web o `X-API-Key`).
- Sensores se habilitan/deshabilitan individualmente desde `/config/sensors`
- Pines y parámetros configurables por sensor
- Calibración por canal (gain/offset/rango)
- Reglas de alarma configurables
- Publicadores meteorológicos configurables en `/config/publishers`

### Compilar
```bash
pio run -e esp32-wroom-w5500
```

**Memoria (v1.104.0):**
- RAM: ~18.8% (61.7 KB / 327 KB)
- Flash: ~87.8% (1.6 MB / 1.8 MB)

---

## 12. Versionado y Releases

**Convención:** SemVer 2.0.0 (`MAJOR.MINOR.PATCH[-preRelease][+buildMeta]`)

| Contexto | Formato | Ejemplo |
|----------|---------|---------|
| Tag Git / Release GitHub | `v` + versión | `v1.103.0` |
| Variable firmware / Manifest JSON | **sin** `v` | `"1.103.0"` |
| CHANGELOG | `[`versión`]` | `## [1.103.0]` |

**Cuatro versiones independientes en el firmware:**
```cpp
#define SEMA_FW_VERSION              "1.103.0"   // Firmware (cada release)
#define SEMA_HW_VERSION              "rev0"      // Hardware (acumulativa: rev0, rev1…)
#define SEMA_CONFIG_SCHEMA_VERSION   1           // Esquema config (entero, sube con migración)
#define SEMA_PROTOCOL_VERSION        1           // Protocolo servidor (entero)
```

**Regla de MAJOR:** Solo si **alguien tiene que cambiar algo a mano** para que siga funcionando (servidor, instalación flasheada, usuario, integraciones). Ver `docs/VERSIONADO.md` §3 tabla de decisión.

**Flujo de release obligatorio (REGLAS-DE-TRABAJO.md §1):**
```
1. pio run (compilar → SUCCESS)
2. Bump versión en include/core/Version.hpp
3. Actualizar firmware_manifest.json con SHA-256 REAL del binario
4. Actualizar CHANGELOG.md (Keep a Changelog)
5. Commit Conventional Commits (un cambio lógico = un commit)
6. Tag + push (git tag -a vX.Y.Z + git push origin main --tags)
7. gh release create vX.Y.Z con artefactos (.bin)
8. Actualizar wiki del proyecto + repo AlessandroKlein/Docs
```

---

## 13. Documentación — Reglas Obligatorias

### Repositorios
- **Código:** `git@github.com:AlessandroKlein/SEMA.git`
- **Docs/wiki unificada:** `git@github.com:AlessandroKlein/Docs.git` (MkDocs Material, GitHub Pages)

### Documentos que se mantienen **siempre** (REGLAS-DE-TRABAJO.md §2-bis)

| Documento | Ubicación | Cuándo |
|-----------|-----------|--------|
| `README.md` | repo código | cada release |
| `CHANGELOG.md` | repo código **y** Docs | cada release |
| `docs/MEJORAS.md` | repo código **y** Docs | al cambiar estado de ítem |
| `docs/IMPLEMENTACION.md` | repo código | al cambiar arquitectura |
| `docs/DUDAS-Y-DECISIONES.md` | repo código | con cada decisión |
| `docs/ESTANDAR-DOCUMENTACION.md` | repo código | si cambia el estándar |
| `docs/REGLAS-DE-TRABAJO.md` | repo código | si cambia una regla |
| Wiki del proyecto | `Invernadero.wiki` | cada release |
| Repo `Docs` | `AlessandroKlein/Docs` | cada release |

### Mapa: Cambio en código → Página Docs a actualizar

| Cambio en el código | Página del Docs |
|---------------------|-----------------|
| Nuevo endpoint REST | `API-REST.md` + `Referencia-de-codigo.md` |
| Sensor nuevo | `Sensores.md` + `Compatibilidad.md` + `Referencia-de-codigo.md` |
| Pin nuevo/cambiado | `Guia-de-pines.md` + `Hardware-y-Conexiones.md` |
| Clase/módulo nuevo | `Referencia-API-interna.md` + `Referencia-de-codigo.md` |
| Release nuevo | `CHANGELOG.md` + `Estadisticas.md` + `Mejoras.md` + `Evolucion.md` |
| Decisión arquitectura | `Decisiones.md` (ADR) |
| Cambio UI/frontend | `Frontend.md` |

### Estándar de página (ESTANDAR-DOCUMENTACION.md)
- Frontmatter: `tags: [sema, temática]`
- Cabecera: `> **Tipo:** … | **Estado:** … | **Fecha:** YYYY-MM-DD`
- Secciones numeradas (`## 1.`, `## 2.`, …)
- Cierre con enlaces: `Ver también: [Página A](A.md) · [Página B](B.md).`
- **Verificar cada dato contra el código**; nunca inventar.
- Tablas **completas** (sin "etc.").
- **Citar la versión** a la que aplica el dato.
- Documentar también **lo que falta** (en `MEJORAS.md`).
- Sincronizar: si existe en repo código y en Docs, **actualizar los dos** en el mismo ciclo.
- Verificar build local: `cd <repo Docs> && python -m mkdocs build` → SUCCESS antes de pushear.

---

## 14. Estado Actual (v1.103.0) — Definition of Done

| Requisito | Estado |
|-----------|:------:|
| Core funcionando | ✅ |
| Configuración persistente (NVS, transaccional) | ✅ |
| Web local + dashboard modular (Gridstack, editable) | ✅ |
| API REST completa + WebSocket | ✅ |
| Sistema de módulos | 🔄 (interfaz + registro; sin módulos reales instalables) |
| Sistema de sensores (17 tipos, 5 interfaces) | ✅ |
| Catálogo configurable vía factoría | ✅ |
| Detección I²C / 1-Wire | ✅ |
| Configuración GPIO / ADC | ✅ |
| MCP23017 / 74HC595 / 74HC165 / MCP23S17 / ADS1115 | ✅ |
| RS485 / Modbus RTU / CAN | ✅ |
| LoRa / Zigbee / Ethernet (dual: LAN8720A + W5500) | ✅ |
| Medición energética | 🔄 (batería por ADC; falta panel solar/MPPT) |
| Almacenamiento (NVS + LittleFS + microSD SPI) | ✅ |
| Histórico (retención por niveles, agregación horaria) | ✅ |
| Alarmas + EventLog persistente + reglas configurables | ✅ |
| Diagnóstico | 🔄 (health monitor + endpoints; falta diagnóstico por sensor) |
| Calibración configurable por canal | ✅ |
| Validación de configuración | ✅ |
| Backup / Importación / Exportación | ✅ |
| OTA con rollback (particiones A/B) | ✅ |
| Seguridad | 🔄 (api_key + server_key + login web + rate limiting + extra_keys revocables; falta TLS/HTTPS, OTA firmado, RBAC completo) |
| Watchdog jerárquico | ✅ |
| Documentación | ✅ |

**Pendientes reales** (ver `docs/PENDIENTES.md`):
- Sistema de módulos reales (instalación/desinstalación/permisos)
- Medición de consumo/corriente (energía)
- Diagnóstico por sensor más profundo
- TLS/HTTPS, OTA firmado, RBAC completo
- Gestión de carga/MPPT panel solar
- Servidor Central (fuera de alcance, proyecto separado)

**Ideas opcionales** (ver `docs/FUTURO.md`): LoRaWAN, Zigbee multi-dispositivo, BLE, CoAP/MQTT-SN, RTC hardware (DS3231), multi-estación, wake por RTC, etc.

---

## 15. Reglas de Trabajo para el Agente (Resumen Crítico)

### Tras CADA cambio de código (REGLAS-DE-TRABAJO.md §1):
1. **Compilar y validar** (`pio run` → SUCCESS)
2. **Bump de versión** semver: `feat`→MINOR, `fix`→PATCH, `BREAKING CHANGE`→MAJOR
3. **Actualizar `firmware_manifest.json`** con versión nueva y **SHA-256 real** del binario
4. **Actualizar `CHANGELOG.md`** (Keep a Changelog: Added/Changed/Fixed/Removed)
5. **Commit** Conventional Commits (`feat(scope): descripción`)
6. **Tag + push** (`git tag -a vX.Y.Z` + `git push origin <rama> --tags`)
7. **Release GitHub** (`gh release create vX.Y.Z` con artefactos)
8. **Actualizar documentación**: wiki del proyecto **y** repo `AlessandroKlein/Docs`

> **Regla de oro:** No dar por terminada una tarea de código sin release + wiki actualizados.

### Código (REGLAS-DE-TRABAJO.md §3):
- Una clase por archivo: `.hpp` en `include/`, `.cpp` en `src/`
- Verificar que compila antes de entregar
- No inventar APIs, librerías, flags o comandos
- No hardcodear secretos (usar NVS/.env)
- No refactorizar código que no se está tocando (salvo cleanup local < 10 líneas)
- Comentar el **por qué**, no el **qué**; usar `// TODO:` / `// FIXME:` con fecha y autor

### Git (REGLAS-DE-TRABAJO.md §4):
- Conventional Commits en inglés
- Un commit por cambio lógico
- No `push --force` a ramas protegidas sin confirmación
- Acciones destructivas → pedir confirmación

---

## 16. Cómo Extender SEMA (Guía Rápida)

### Agregar un sensor nuevo:
1. Crear `include/core/sensors/MiSensor.hpp` y `src/core/sensors/MiSensor.cpp` implementando interfaz `Sensor` (`id()`, `model()`, `interface()`, `begin()`, `measure()`, `healthy()`).
2. Registrar modelo en `SensorFactory::create()`.
3. Listo: usable desde config con `"model": "MiSensor"`.

### Agregar un endpoint:
1. Declarar `void onXyz();` en `HttpServer.hpp`.
2. Implementar en `HttpServer.cpp` (construir JSON + `server_.send(...)`).
3. Registrar en `HttpServer::begin()` con `server_.on("/api/v1/xyz", HTTP_GET, ...)`.

### Agregar una regla de alarma:
```cpp
rules_.addRule({"high_temp", "EXT", "temperature", RuleOp::Gt, 40.0f});
```
Cuando `EXT:temperature > 40` → evento `Alarm`.

---

## 17. Referencias Rápidas

| Archivo | Qué contiene |
|---------|--------------|
| `README.md` | Especificación completa (433 secciones) |
| `docs/GUIA.md` | Guía de inicio (concepto, hardware, config, API, código) |
| `docs/CONTINUACION.md` | Estado actual + pendientes + flujo para retomar |
| `docs/MEJORAS.md` | Definition of Done + roadmap por fases |
| `docs/DUDAS-Y-DECISIONES.md` | ADR D-0001…D-0060 (contrato arquitectónico) |
| `docs/IMPLEMENTACION.md` | Arquitectura técnica + especificación base del Core |
| `docs/VERSIONADO.md` | Convención SemVer + tags + flujo release |
| `docs/ESTANDAR-DOCUMENTACION.md` | Estándar wiki + formatos + checklist |
| `docs/REGLAS-DE-TRABAJO.md` | Reglas obligatorias para el agente IA |
| `DESIGN-SYSTEM.md` | Design System transversal (Simple por fuera, Modular por dentro) |
| `include/core/Version.hpp` | Versiones actuales (FW, HW, schema, protocolo) |
| `firmware_manifest.json` | Binarios por board + SHA-256 |
| `CHANGELOG.md` | Historial completo de versiones |
| `platformio.ini` | Build config + envs + lib_deps |
| `include/hw/HwProfile.hpp` | Perfil hardware compile-time (pines, features, CS) |

---

## 18. Nota Importante para Cada Petición

> **Cada vez que se realice una modificación en `AlessandroKlein/SEMA`, DEBE actualizarse la documentación correspondiente en `AlessandroKlein/Docs` en el mismo ciclo.**

Esto incluye:
- Actualizar `CHANGELOG.md` en ambos repos
- Actualizar `docs/MEJORAS.md` si cambia estado de un ítem
- Actualizar `docs/IMPLEMENTACION.md` si cambia arquitectura
- Actualizar `docs/DUDAS-Y-DECISIONES.md` si hay decisión nueva
- Actualizar páginas específicas del Docs según el mapa de cambios
- Verificar `mkdocs build` en el repo Docs antes de pushear
- Sincronizar wiki del proyecto (`Invernadero.wiki`) si aplica

**No se considera terminada una tarea hasta que código + release + docs (ambos repos) estén actualizados.**