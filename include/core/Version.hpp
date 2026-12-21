#pragma once

// =============================================================================
// SEMA — Versiones del firmware
// =============================================================================
// Convención de numeración: ver docs/VERSIONADO.md
//
//   SEMA_FW_VERSION             → versión del firmware (SemVer, sin prefijo "v")
//   SEMA_HW_VERSION             → revisión del hardware (acumulativa)
//   SEMA_CONFIG_SCHEMA_VERSION  → esquema del JSON de configuración (entero)
//   SEMA_PROTOCOL_VERSION       → protocolo con el servidor central (entero)
//
// El prefijo "v" minúscula se reserva para tags de git y releases de GitHub.
//
// ⚠️ FUENTE DE VERDAD: estos mismos valores se inyectan en la compilación por
// `-D` en `platformio.ini` (build_flags de cada env). PlatformIO 6.2 clona el
// entorno para cada librería, por lo que ESP32-Base también descubre este
// header del consumidor. Mantener ambos en sincronía al cambiar de versión.

#define SEMA_FW_VERSION              "1.117.0"
#define SEMA_HW_VERSION              "rev0"
#define SEMA_CONFIG_SCHEMA_VERSION   1
#define SEMA_PROTOCOL_VERSION        1

// Frontera de identidad del firmware con ESP32-Base.
#ifndef BASE_FW_VERSION
#define BASE_FW_VERSION SEMA_FW_VERSION
#endif
#ifndef BASE_HW_VERSION
#define BASE_HW_VERSION SEMA_HW_VERSION
#endif
#ifndef BASE_CONFIG_SCHEMA_VERSION
#define BASE_CONFIG_SCHEMA_VERSION SEMA_CONFIG_SCHEMA_VERSION
#endif
#ifndef BASE_PROTOCOL_VERSION
#define BASE_PROTOCOL_VERSION SEMA_PROTOCOL_VERSION
#endif
