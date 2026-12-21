# SEMA — Sistema de Estación Meteorológica Autónoma

Firmware C/C++ para ESP32 con PlatformIO + Arduino. El hardware define las capacidades y la web local configura sensores, buses, pines, alarmas y publicadores sin recompilar.

**Firmware:** `1.117.0` · **ESP32-Base:** `0.14.1` · **Hardware:** `rev0` · **Config schema / protocolo:** `1 / 1`

## Repositorios

| Proyecto | URL | Rol |
|---|---|---|
| SEMA | https://github.com/AlessandroKlein/SEMA | Dominio meteorológico y configuración del firmware |
| ESP32-Base | https://github.com/AlessandroKlein/ESP32-Base | Runtime, red, web, configuración, storage y publicadores |
| Docs | https://github.com/AlessandroKlein/Docs | Documentación unificada ES/EN |

## Inicio rápido

```bash
gh repo clone AlessandroKlein/SEMA
cd SEMA
pio run -j 1 -e esp32doit-devkit-v1
```

La dependencia se fija de forma inmutable en `platformio.ini`:

```ini
lib_deps = https://github.com/AlessandroKlein/ESP32-Base.git#v0.14.1
```

El binario queda en `.pio/build/esp32doit-devkit-v1/firmware.bin`. Para flashear por USB:

```bash
pio run -j 1 -e esp32doit-devkit-v1 -t upload
pio device monitor -b 115200
```

## Environments

| Environment | Identidad OTA | Flash | Perfil |
|---|---|---:|---|
| `esp32doit-devkit-v1` | `esp32-wroom-4mb` | 4 MB | Modular, LAN8720A |
| `esp32-s3-devkitc-1` | `esp32-s3-8mb` | 8 MB | Modular, W5500 |
| `esp32-c6-devkitc-1` | `esp32-c6-8mb` | 8 MB | Modular, periféricos industriales deshabilitados |
| `esp32-c3-devkitm-1` | `esp32-c3-4mb` | 4 MB | Esclavo mesh, web/Ethernet deshabilitados |
| `esp32-s2-saola-1` | `esp32-s2-4mb` | 4 MB | Esclavo mesh, web/Ethernet deshabilitados |
| `esp32-wroom-32u` | `esp32-wroom32u-16mb` | 16 MB | PCB, pines fijos |
| `esp32-wroom-32u-32mb` | `esp32-wroom32u-32mb` | 32 MB | PCB, pines fijos |
| `esp32-wroom-w5500` | `esp32-wroom-w5500` | 4 MB | Modular, W5500 |
| `esp32-wroom-pcb-w5500` | `esp32-wroom-pcb-w5500` | 4 MB | PCB producción, W5500 y pines fijos |
| `demo` | usa `esp32-wroom-4mb` | 4 MB | `SEMA_DEMO=1`, valores ficticios |

P4 permanece deshabilitado. Las variantes modular (`SEMA_PINS_FROM_FILE=0`) y PCB (`=1`) comparten el mismo código.

## Estructura

```text
include/hw/HwProfile.hpp       # identidad, pines y puente SEMA_* → BASE_*
include/core/Version.hpp       # versión SEMA y exports de identidad a Base
include/config_master.h        # flags y validaciones del proyecto
include/core/sensors/          # interfaces y drivers meteorológicos
include/core/derived/          # DerivedCalculator
include/core/prediction/       # ForecastEngine
src/core/SemaGlue.cpp          # hooks de dominio registrados en Base
src/core/sensors/              # implementaciones de sensores y factoría
src/main.cpp                   # setup()/loop(), excluidos en tests
test/                          # tres suites Arduino aisladas
docs/                          # documentación operativa del repositorio
partitions_*.csv               # particiones OTA para 4/8/16/32 MB
firmware_manifest.json         # artefactos OTA y SHA-256
```

ESP32-Base posee la infraestructura genérica. SEMA posee sus headers de identidad/versión/hardware, los sensores, las magnitudes derivadas, el pronóstico y los hooks de dominio.

## Compilación y pruebas

Matriz completa:

```bash
pio run -j 1 \
  -e esp32doit-devkit-v1 -e esp32-s3-devkitc-1 -e esp32-c6-devkitc-1 \
  -e esp32-c3-devkitm-1 -e esp32-s2-saola-1 -e esp32-wroom-32u \
  -e demo -e esp32-wroom-w5500 -e esp32-wroom-32u-32mb \
  -e esp32-wroom-pcb-w5500
```

Compilar los tres suites sin flashear ni ejecutar:

```bash
pio test -e esp32doit-devkit-v1 --without-uploading --without-testing
```

Con un WROOM conectado, `pio test -e esp32doit-devkit-v1` ejecuta DerivedCalculator, ForecastEngine y SemaSensorFactory. La compilación de tests no equivale a ejecución en hardware.

## Documentación

- [Guía de inicio](https://alessandroklein.github.io/Docs/sema/Guia-de-inicio/)
- [Arquitectura](https://alessandroklein.github.io/Docs/sema/Arquitectura/)
- [ESP32-Base](https://alessandroklein.github.io/Docs/esp32-base/Home/)
- [Getting started (English)](https://alessandroklein.github.io/Docs/en/sema/Guia-de-inicio/)
- [ESP32-Base (English)](https://alessandroklein.github.io/Docs/en/esp32-base/Home/)
- [Continuación y pendientes del repo](docs/CONTINUACION.md)
- [Flujo de versionado y releases](docs/VERSIONADO.md)
