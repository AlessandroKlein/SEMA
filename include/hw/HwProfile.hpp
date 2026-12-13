#pragma once

// =============================================================================
// SEMA — Perfil de hardware (compile-time)
// =============================================================================
// Se selecciona mediante build_flags en platformio.ini. Es la única fuente de
// verdad del hardware: board, features, transceivers, origen de pines y bus SPI.
//
//   Board (variante de silicio):
//     -D BOARD_ESP32_WROOM     ESP32 clásico 4 MB (MAC Ethernet nativa, VSPI)
//     -D BOARD_ESP32_WROOM32U  ESP32-WROOM-32U 16 MB (PCB futura)
//     -D BOARD_ESP32_S3        ESP32-S3 8 MB (SPI FSPI, sin MAC nativa)
//     -D BOARD_ESP32_C3        ESP32-C3 4 MB (RISC-V, esclavo mesh)
//     -D BOARD_ESP32_S2        ESP32-S2 4 MB (Xtensa 1 núcleo, esclavo mesh)
//     -D BOARD_ESP32_C6        ESP32-C6 8 MB (RISC-V, 802.15.4)
//     -D BOARD_ESP32_WROOM_W5500 ESP32 clásico 4 MB + W5500 SPI (PCB custom)
//     -D BOARD_ESP32_P4        ESP32-P4 32 MB (RISC-V, W5500 SPI)
//
//   Features (0 = no compilar; reduce firmware):
//     -D SEMA_USE_ETHERNET=0  -D SEMA_USE_LORA=0  -D SEMA_USE_MODBUS=0
//     -D SEMA_USE_CAN=0       -D SEMA_USE_ZIGBEE=0
//
//   Transceiver RS485 (Modbus):
//     -D SEMA_MODBUS_ISOLATED=1  → TD501D485H  (aislado)
//     -D SEMA_MODBUS_ISOLATED=0  → SN65HVD75DR (sin aislar)
//
//   Origen de pines:
//     -D SEMA_PINS_FROM_FILE=1   → pines fijos desde config_master.h (PCB);
//                                  no configurables desde la web.
//     -D SEMA_PINS_FROM_FILE=0   → pines configurables en runtime (web).
// =============================================================================

#if !defined(BOARD_ESP32_WROOM) && !defined(BOARD_ESP32_S3) && !defined(BOARD_ESP32_WROOM32U) && !defined(BOARD_ESP32_P4) && !defined(BOARD_ESP32_C6) && !defined(BOARD_ESP32_C3) && !defined(BOARD_ESP32_S2) && !defined(BOARD_ESP32_WROOM_W5500)
#error "Define BOARD_ESP32_WROOM, BOARD_ESP32_WROOM32U, BOARD_ESP32_S3, BOARD_ESP32_C3, BOARD_ESP32_S2, BOARD_ESP32_P4, BOARD_ESP32_C6 o BOARD_ESP32_WROOM_W5500 en build_flags"
#endif

// Incluir configuración maestra de hardware (pines, I2C, flags)
// Este archivo DEBE estar en include/config_master.h (copia del template ESP32-Base)
#include "config_master.h"

// --- Identidad de la board (para OTA / manifest) ---
#if defined(BOARD_ESP32_WROOM)
#define SEMA_BOARD_ID "esp32-wroom-4mb"
#define SEMA_FLASH_MB 4
#define SEMA_BOARD_NATIVE_ETH 1
#elif defined(BOARD_ESP32_WROOM32U_32MB)
#define SEMA_BOARD_ID "esp32-wroom32u-32mb"
#define SEMA_FLASH_MB 32
#define SEMA_BOARD_NATIVE_ETH 1
#elif defined(BOARD_ESP32_WROOM32U)
#define SEMA_BOARD_ID "esp32-wroom32u-16mb"
#define SEMA_FLASH_MB 16
#define SEMA_BOARD_NATIVE_ETH 1
#elif defined(BOARD_ESP32_S3)
#define SEMA_BOARD_ID "esp32-s3-8mb"
#define SEMA_FLASH_MB 8
#define SEMA_BOARD_NATIVE_ETH 0
#elif defined(BOARD_ESP32_C6)
// ESP32-C6: RISC-V single-core, WiFi 6 + BLE 5 + 802.15.4 (Matter/Thread/
// Zigbee). Sin MAC Ethernet nativa ni controlador CAN (TWAI). Objetivo: esclavo
// que descarga web/Ethernet del principal, o coordinador 802.15.4.
#define SEMA_BOARD_ID "esp32-c6-8mb"
#define SEMA_FLASH_MB 8
#define SEMA_BOARD_NATIVE_ETH 0
#elif defined(BOARD_ESP32_C3)
// ESP32-C3: RISC-V single-core, WiFi 4 + BLE 5. Sin MAC Ethernet nativa.
// Objetivo: esclavo ligero de la malla (web/Ethernet deshabilitados por flag).
#define SEMA_BOARD_ID "esp32-c3-4mb"
#define SEMA_FLASH_MB 4
#define SEMA_BOARD_NATIVE_ETH 0
#elif defined(BOARD_ESP32_S2)
// ESP32-S2: Xtensa single-core, WiFi 4 (sin BLE), USB-OTG. Sin MAC Ethernet
// nativa. Objetivo: esclavo ligero de la malla (web/Ethernet deshabilitados).
#define SEMA_BOARD_ID "esp32-s2-4mb"
#define SEMA_FLASH_MB 4
#define SEMA_BOARD_NATIVE_ETH 0
#elif defined(BOARD_ESP32_P4)
// ESP32-P4: RISC-V sin WiFi/BT ni MAC Ethernet nativa (usa W5500 por SPI).
// Perfil experimental: la web local de configuración depende de WiFi.
#define SEMA_BOARD_ID "esp32-p4-32mb"
#define SEMA_FLASH_MB 32
#define SEMA_BOARD_NATIVE_ETH 0
#elif defined(BOARD_ESP32_WROOM_W5500)
// ESP32 clásico con W5500 SPI Ethernet (PCB personalizada).
#define SEMA_BOARD_ID "esp32-wroom-w5500"
#define SEMA_FLASH_MB 4
#define SEMA_BOARD_NATIVE_ETH 0
#endif

// --- PHY Ethernet: flag explícito gana sobre el default de la board ---
//   -D SEMA_ETH_PHY_LAN8720A → LAN8720A por RMII (requiere MAC Ethernet nativa)
//   -D SEMA_ETH_PHY_W5500    → W5500 por SPI (ahorra pines; sin MAC nativa)
// Sin flag: se usa el default de la board (SEMA_BOARD_NATIVE_ETH).
#ifndef SEMA_NATIVE_ETH
#if defined(SEMA_ETH_PHY_LAN8720A) && SEMA_ETH_PHY_LAN8720A == 1
#define SEMA_NATIVE_ETH 1
#elif defined(SEMA_ETH_PHY_W5500) && SEMA_ETH_PHY_W5500 == 1
#define SEMA_NATIVE_ETH 0
#else
#define SEMA_NATIVE_ETH SEMA_BOARD_NATIVE_ETH
#endif
#endif

#define SEMA_ON 1
#define SEMA_OFF 0

// --- Features (por defecto todas activas) — usar flags de config_master.h ---
#ifndef SEMA_USE_ETHERNET
#define SEMA_USE_ETHERNET USE_ETHERNET
#endif
#ifndef SEMA_USE_LORA
#define SEMA_USE_LORA USE_LORA
#endif
#ifndef SEMA_USE_MODBUS
#define SEMA_USE_MODBUS USE_MODBUS_RTU
#endif
#ifndef SEMA_USE_CAN
#define SEMA_USE_CAN USE_CAN
#endif
#ifndef SEMA_USE_ZIGBEE
#define SEMA_USE_ZIGBEE USE_ZIGBEE
#endif
// Registro de desplazamiento en cascada (74HC595/74HC165). Beta: deshabilitado
// por defecto hasta completar su driver (cascada, niveles lógicos, etc.).
#ifndef SEMA_USE_SHIFT
#define SEMA_USE_SHIFT USE_SHIFT_REG
#endif

// --- Transceiver RS485 ---
#ifndef SEMA_MODBUS_ISOLATED
#define SEMA_MODBUS_ISOLATED MODBUS_ISOLATED
#endif
#if SEMA_MODBUS_ISOLATED
#define SEMA_MODBUS_TRANSCEIVER "TD501D485H"   // aislado galvánicamente
#else
#define SEMA_MODBUS_TRANSCEIVER "SN65HVD75DR"  // sin aislamiento
#endif

// --- Origen de pines ---
#ifndef SEMA_PINS_FROM_FILE
#define SEMA_PINS_FROM_FILE PINS_FROM_FILE
#endif

// Modo demo: muestra todas las páginas y genera valores ficticios dentro del
// rango estándar de cada magnitud (para probar la web sin sensores conectados).
#ifndef SEMA_DEMO
#define SEMA_DEMO SEMA_OFF
#endif

// =============================================================================
// Bus SPI y chip-select (CS) — mapeados desde config_master.h
// =============================================================================
// LoRa (RadioLib) usa el objeto SPI de Arduino (FSPI/VSPI). El W5500 usa el
// driver ESP-IDF en un periférico SPI distinto (para no chocar con RadioLib).
// Cada módulo se selecciona con su propio CS.

// --- LoRa (bus SPI de Arduino) ---
#if defined(BOARD_ESP32_S3)
#define SEMA_SPI_SCK PIN_HSPI_SCK
#define SEMA_SPI_MISO PIN_HSPI_MISO
#define SEMA_SPI_MOSI PIN_HSPI_MOSI
#define SEMA_SPI_CS PIN_HSPI_CS
#else  // WROOM / WROOM32U (VSPI)
#define SEMA_SPI_SCK PIN_SPI_SCK
#define SEMA_SPI_MISO PIN_SPI_MISO
#define SEMA_SPI_MOSI PIN_SPI_MOSI
#define SEMA_SPI_CS PIN_SPI_CS
#endif

// --- Chip-select de cada dispositivo ---
#define SEMA_CS_LORA PIN_CS_LORA
#define SEMA_CS_ETHERNET_W5500 PIN_CS_W5500

// --- MicroSD (SPI, no SDMMC) ---
#define SEMA_PIN_SD_CS PIN_CS_SD

// --- W5500 (driver ESP-IDF, periférico SPI dedicado) ---
#if defined(BOARD_ESP32_S3)
#define SEMA_ETH_SPI_HOST 2          // SPI3_HOST (HSPI), separado del SPI de Arduino
#define SEMA_ETH_SPI_SCK PIN_ETH_W5500_SCK
#define SEMA_ETH_SPI_MISO PIN_ETH_W5500_MISO
#define SEMA_ETH_SPI_MOSI PIN_ETH_W5500_MOSI
#elif defined(BOARD_ESP32_WROOM_W5500)
// PCB custom: VSPI (SPI2_HOST) con pines de config_master.h
#define SEMA_ETH_SPI_HOST 1          // SPI2_HOST (VSPI)
#define SEMA_ETH_SPI_SCK PIN_ETH_W5500_SCK
#define SEMA_ETH_SPI_MISO PIN_ETH_W5500_MISO
#define SEMA_ETH_SPI_MOSI PIN_ETH_W5500_MOSI
#else
#define SEMA_ETH_SPI_HOST 1          // SPI2_HOST (no usado: WROOM usa LAN8720A)
#define SEMA_ETH_SPI_SCK PIN_SPI_SCK
#define SEMA_ETH_SPI_MISO PIN_SPI_MISO
#define SEMA_ETH_SPI_MOSI PIN_SPI_MOSI
#endif

// =============================================================================
// Pines — mapeados desde config_master.h (usados por drivers)
// =============================================================================
#define SEMA_PIN_CAN_TX PIN_CAN_TX
#define SEMA_PIN_CAN_RX PIN_CAN_RX

#define SEMA_PIN_MODBUS_RX PIN_MODBUS_RX
#define SEMA_PIN_MODBUS_TX PIN_MODBUS_TX
#define SEMA_PIN_MODBUS_DERE PIN_MODBUS_DE_RE

#define SEMA_PIN_ZIGBEE_RX PIN_ZIGBEE_RX
#define SEMA_PIN_ZIGBEE_TX PIN_ZIGBEE_TX

#define SEMA_PIN_LORA_RST PIN_LORA_RST
#define SEMA_PIN_LORA_DIO1 PIN_LORA_DIO1
#define SEMA_PIN_LORA_BUSY PIN_LORA_BUSY

// =============================================================================
// Ethernet LAN8720A (RMII) — pines oficiales Espressif para ESP32 WROOM
// =============================================================================
// MDC y MDIO son configurables por software (ETH.begin). El resto son fijos del
// MAC EMAC interno del ESP32 y NO se pueden reasignar.
#define SEMA_PIN_ETH_MDC PIN_ETH_MDC
#define SEMA_PIN_ETH_MDIO PIN_ETH_MDIO
#define SEMA_PIN_ETH_PHY_ADDR PIN_ETH_PHY_ADDR
#define SEMA_PIN_ETH_POWER PIN_ETH_POWER
// Fijos RMII (hardware EMAC, solo informativo):
#define SEMA_PIN_ETH_TXD0 PIN_ETH_TXD0
#define SEMA_PIN_ETH_TXD1 PIN_ETH_TXD1
#define SEMA_PIN_ETH_TX_EN PIN_ETH_TX_EN
#define SEMA_PIN_ETH_RXD0 PIN_ETH_RXD0
#define SEMA_PIN_ETH_RXD1 PIN_ETH_RXD1
#define SEMA_PIN_ETH_CRS_DV PIN_ETH_CRS_DV
#define SEMA_PIN_ETH_RX_ER PIN_ETH_RX_ER
#define SEMA_PIN_ETH_REF_CLK PIN_ETH_REF_CLK

#define SEMA_PIN_ETH_W5500_RST PIN_ETH_W5500_RST
#define SEMA_PIN_ETH_W5500_IRQ PIN_ETH_W5500_IRQ

// =============================================================================
// Pines de sensores — mapeados desde config_master.h
// =============================================================================
// I2C
#define SEMA_PIN_I2C_SDA PIN_I2C_SDA
#define SEMA_PIN_I2C_SCL PIN_I2C_SCL

// OneWire (DS18B20)
#define SEMA_PIN_ONEWIRE PIN_ONEWIRE

// ADC
#define SEMA_PIN_MQ7_ADC PIN_ADC_CO
#define SEMA_PIN_UV_ADC PIN_ADC_SOLAR
#define SEMA_PIN_BATTERY_ADC PIN_ADC_BATTERY
#define SEMA_PIN_WIND_DIR PIN_ADC_WIND_DIR

// UART (PMS5003)
#define SEMA_PIN_PMS5003_TX PIN_UART_TX
#define SEMA_PIN_PMS5003_RX PIN_UART_RX

// PCNT
#define SEMA_PIN_WIND_SPEED PIN_PCNT_WIND_SPEED
#define SEMA_PIN_RAIN PIN_PCNT_RAIN

// W5500 SPI
#define SEMA_PIN_ETH_W5500_CS PIN_ETH_W5500_CS
#define SEMA_PIN_ETH_W5500_RST PIN_ETH_W5500_RST
#define SEMA_PIN_ETH_W5500_IRQ PIN_ETH_W5500_IRQ

// SD card SPI
#define SEMA_PIN_SD_CS PIN_CS_SD

// LoRa SPI
#define SEMA_PIN_LORA_CS PIN_CS_LORA

// =============================================================================
// Validadores de pines (informativo, usado por la web)
// =============================================================================
// Lista de pines disponibles para cada interfaz. La web puede mostrar estos
// como opciones válidas para que el usuario no asigne pines imposibles.
// (Completar según need; por ahora básicos).

// Pines ADC válidos (ESP32: 0, 2, 4, 12-15, 25-27, 32-39)
#define SEMA_ADC_PINS "0,2,4,12,13,14,15,25,26,27,32,33,34,35,36,39"

// Pines I2C válidos (cualquier GPIO con pull-up, excepto strapping)
#define SEMA_I2C_PINS "21,22,18,19,23,25,26,27,32,33"

// Pines OneWire válidos (cualquier GPIO)
#define SEMA_ONEWIRE_PINS "27,4,5,12,13,14,15,16,17,18,19,21,22,23,25,26,32,33"

// Pines PCNT válidos (0-31, algunos reservados)
#define SEMA_PCNT_PINS "4,5,12,13,14,15,16,17,18,19,21,22,23,25,26,27,32,33"

// Pines UART válidos (cualquier GPIO, TX: 0-31, RX: 0-31)
#define SEMA_UART_TX_PINS "1,3,4,5,12,13,14,15,16,17,18,19,21,22,23,25,26,27,32,33"
#define SEMA_UART_RX_PINS "0,3,4,5,12,13,14,15,16,17,18,19,21,22,23,25,26,27,32,33"

// Pines SPI válidos (VSPI: 14,12,15,5 / FSPI: 14,12,13,15 / HSPI: 14,12,13,15)
#define SEMA_SPI_PINS "14,12,15,5,13"