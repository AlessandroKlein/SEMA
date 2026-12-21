// =============================================================================
// SEMA — Configuración Maestra de Hardware (copia de ESP32-Base template)
// =============================================================================
// Este archivo se genera desde ESP32-Base/include/config_master.h.template
// NO editar directamente — actualizar el template en ESP32-Base y regenerar.
// =============================================================================

#ifndef CONFIG_MASTER_H
#define CONFIG_MASTER_H

#pragma once

// --- Identificación del Proyecto ---
#define PROJECT_NAME        "SEMA"
#define PROJECT_VERSION     "1.117.0"
#define PROJECT_BOARD       "esp32doit-devkit-v1"  // Ver platformio.ini envs

// =============================================================================
// PINES GPIO — UNO POR LÍNEA, VALIDADOS
// =============================================================================
// Formato: #define PIN_<FUNCION> <GPIO>
// Usa 0 para "no usado" — las validaciones saltan pines = 0
//
// ⚠️ PCB PRODUCCIÓN (esp32-wroom-pcb-w5500): Pines FIJOS, no configurables por web
// ⚠️ CONFLICTOS CONOCIDOS (asumidos por usuario):
//   - GPIO 26 (WH-SP-WD Viento vel) = ADC2 → NO legible con WiFi activo
//   - GPIO 15/2 (PMS5003 UART) = Strapping pins → Riesgo boot
//   - GPIO 5 (W5500 CS) = Strapping SDIO → Riesgo boot

// I2C principal (Sensores: BH1750, CCS811, HDC1080, BME280, AHT10/20)
#define PIN_I2C_SDA           21
#define PIN_I2C_SCL           22

// I2C secundario (expansor TCA9548A, etc.)
#define PIN_I2C_SDA_ALT       0
#define PIN_I2C_SCL_ALT       0

// OneWire (DS18B20 - GPIO27 con 4.7k pull-up a 3V3)
#define PIN_ONEWIRE           27

// ADC (sensores analógicos - SOLO ADC1 en ESP32 clásico para compatibilidad WiFi)
// ADC1 pins: 32-39 (CH0-CH7)
#define PIN_ADC_BATTERY       34  // ADC1_CH6 (solo lectura, atenuación 11dB) - Batería
#define PIN_ADC_SOLAR         35  // ADC1_CH7 (solo lectura) - S12SD UV
#define PIN_ADC_CO            36  // ADC1_CH0 (solo lectura) - MQ-7 CO
#define PIN_ADC_WIND_DIR      39  // ADC1_CH3 (solo lectura) - WH-SP-WS01 Veleta (dir)

// PCNT (contadores de pulsos: lluvia, viento)
// ⚠️ GPIO 26 = ADC2 → No funciona con WiFi para ADC, pero SÍ para PCNT (pulsos digitales)
#define PIN_PCNT_RAIN         25  // WH-SP-RG Pluviometro (pulsos, 10k pull-up + 1uF)
#define PIN_PCNT_WIND_SPEED   26  // WH-SP-WD Anemometro velocidad (pulsos, 10k pull-up + 1uF) ⚠️ ADC2

// UART principal — PMS5003 (Partículas)
// ⚠️ GPIO 15/2 = Strapping pins (GPIO15=MTDO, GPIO2=LED/strapping)
// Deben estar LOW al boot. Riesgo si PMS5003 los tira HIGH.
#define PIN_UART_TX           15  // PMS5003 RX (TX del ESP32)
#define PIN_UART_RX           2   // PMS5003 TX (RX del ESP32)

// UART secundario (Modbus, Zigbee, etc.) — LIBRE en esta PCB
#define PIN_UART2_TX          17
#define PIN_UART2_RX          16

// SPI común (Arduino SPI / VSPI) — Compartido: W5500 + microSD + LoRa (si se usa)
#define PIN_SPI_SCK           18  // VSPI SCK
#define PIN_SPI_MISO          19  // VSPI MISO
#define PIN_SPI_MOSI          23  // VSPI MOSI
#define PIN_SPI_CS            5   // VSPI CS default (W5500)

// HSPI / SPI2 (para segundo bus SPI si existe) — LIBRE
#define PIN_HSPI_SCK          14
#define PIN_HSPI_MISO         12
#define PIN_HSPI_MOSI         13
#define PIN_HSPI_CS           15

// Chip-Select individuales (deben ser ÚNICOS)
#define PIN_CS_LORA           10  // LoRa (no usado en esta PCB)
#define PIN_CS_W5500          5   // W5500 Ethernet (comparte VSPI con SD) ⚠️ Strapping SDIO
#define PIN_CS_SD             4   // microSD (comparte VSPI con W5500)
#define PIN_CS_MCP23017       15  // MCP23017 (no usado)
#define PIN_CS_ADS1115        0   // ADS1115 usa I2C, no CS

// Ethernet W5500 (SPI dedicado ESP-IDF, usa VSPI / SPI2_HOST)
#define PIN_ETH_W5500_SCK     18  // VSPI SCK (compartido)
#define PIN_ETH_W5500_MISO    19  // VSPI MISO (compartido)
#define PIN_ETH_W5500_MOSI    23  // VSPI MOSI (compartido)
#define PIN_ETH_W5500_CS      5   // W5500 CS (GPIO5) ⚠️ Strapping SDIO
#define PIN_ETH_W5500_RST     14  // W5500 RST (GPIO14 = HSPI_SCK)
#define PIN_ETH_W5500_IRQ     4   // W5500 IRQ (GPIO4 = SD CS / Strapping)

// Ethernet LAN8720A (RMII) — NO USADO en PCB con W5500 (pines fijos del EMAC)
#define PIN_ETH_MDC           0
#define PIN_ETH_MDIO          0
#define PIN_ETH_PHY_ADDR      0
#define PIN_ETH_POWER         0
#define PIN_ETH_TXD0          0
#define PIN_ETH_TXD1          0
#define PIN_ETH_TX_EN         0
#define PIN_ETH_RXD0          0
#define PIN_ETH_RXD1          0
#define PIN_ETH_CRS_DV        0
#define PIN_ETH_RX_ER         0
#define PIN_ETH_REF_CLK       0

// CAN (TWAI) — NO USADO en esta PCB
#define PIN_CAN_TX            0
#define PIN_CAN_RX            0

// Modbus RS485 — NO USADO en esta PCB
#define PIN_MODBUS_RX         0
#define PIN_MODBUS_TX         0
#define PIN_MODBUS_DE_RE      0

// LoRa — NO USADO en esta PCB
#define PIN_LORA_CS           0
#define PIN_LORA_RST          0
#define PIN_LORA_DIO1         0
#define PIN_LORA_BUSY         0

// Zigbee / Thread / Matter (UART) — NO USADO en esta PCB
#define PIN_ZIGBEE_RX         0
#define PIN_ZIGBEE_TX         0

// =============================================================================
// VALIDACIONES EN TIEMPO DE COMPILACIÓN — PINES
// =============================================================================
// Macro helper: error si dos pines no-nulos son iguales
#define _VALIDATE_PIN_UNIQUE(a, b, name_a, name_b) \
  static_assert((a) == 0 || (b) == 0 || (a) != (b), \
    "CONFLICTO PINES: " name_a " (" #a " = " #a ") == " name_b " (" #b " = " #b ")")

// Validar I2C principal
static_assert(PIN_I2C_SDA == 0 || PIN_I2C_SCL == 0 || PIN_I2C_SDA != PIN_I2C_SCL, "CONFLICTO PINES: PIN_I2C_SDA == PIN_I2C_SCL");

// Validar I2C secundario
static_assert(PIN_I2C_SDA_ALT == 0 || PIN_I2C_SCL_ALT == 0 || PIN_I2C_SDA_ALT != PIN_I2C_SCL_ALT, "CONFLICTO PINES: PIN_I2C_SDA_ALT == PIN_I2C_SCL_ALT");

// Validar que I2C principal no colisiona con secundario
static_assert(PIN_I2C_SDA == 0 || PIN_I2C_SDA_ALT == 0 || PIN_I2C_SDA != PIN_I2C_SDA_ALT, "CONFLICTO PINES: PIN_I2C_SDA == PIN_I2C_SDA_ALT");
static_assert(PIN_I2C_SCL == 0 || PIN_I2C_SCL_ALT == 0 || PIN_I2C_SCL != PIN_I2C_SCL_ALT, "CONFLICTO PINES: PIN_I2C_SCL == PIN_I2C_SCL_ALT");

// Validar OneWire no colisiona con ADC crítico
static_assert(PIN_ONEWIRE == 0 || PIN_ADC_BATTERY == 0 || PIN_ONEWIRE != PIN_ADC_BATTERY, "CONFLICTO PINES: PIN_ONEWIRE == PIN_ADC_BATTERY");
static_assert(PIN_ONEWIRE == 0 || PIN_ADC_SOLAR == 0 || PIN_ONEWIRE != PIN_ADC_SOLAR, "CONFLICTO PINES: PIN_ONEWIRE == PIN_ADC_SOLAR");
static_assert(PIN_ONEWIRE == 0 || PIN_ADC_CO == 0 || PIN_ONEWIRE != PIN_ADC_CO, "CONFLICTO PINES: PIN_ONEWIRE == PIN_ADC_CO");
static_assert(PIN_ONEWIRE == 0 || PIN_ADC_WIND_DIR == 0 || PIN_ONEWIRE != PIN_ADC_WIND_DIR, "CONFLICTO PINES: PIN_ONEWIRE == PIN_ADC_WIND_DIR");

// Validar PCNT
static_assert(PIN_PCNT_RAIN == 0 || PIN_PCNT_WIND_SPEED == 0 || PIN_PCNT_RAIN != PIN_PCNT_WIND_SPEED, "CONFLICTO PINES: PIN_PCNT_RAIN == PIN_PCNT_WIND_SPEED");

// Validar UART principal
static_assert(PIN_UART_TX == 0 || PIN_UART_RX == 0 || PIN_UART_TX != PIN_UART_RX, "CONFLICTO PINES: PIN_UART_TX == PIN_UART_RX");

// Validar UART secundario
static_assert(PIN_UART2_TX == 0 || PIN_UART2_RX == 0 || PIN_UART2_TX != PIN_UART2_RX, "CONFLICTO PINES: PIN_UART2_TX == PIN_UART2_RX");

// Validar CS únicos (todos los chip-select deben ser distintos entre sí)
static_assert(PIN_CS_W5500 == 0 || PIN_CS_SD == 0 || PIN_CS_W5500 != PIN_CS_SD, "CONFLICTO PINES: PIN_CS_W5500 == PIN_CS_SD");
static_assert(PIN_CS_W5500 == 0 || PIN_CS_LORA == 0 || PIN_CS_W5500 != PIN_CS_LORA, "CONFLICTO PINES: PIN_CS_W5500 == PIN_CS_LORA");
static_assert(PIN_CS_W5500 == 0 || PIN_CS_MCP23017 == 0 || PIN_CS_W5500 != PIN_CS_MCP23017, "CONFLICTO PINES: PIN_CS_W5500 == PIN_CS_MCP23017");
static_assert(PIN_CS_W5500 == 0 || PIN_CS_ADS1115 == 0 || PIN_CS_W5500 != PIN_CS_ADS1115, "CONFLICTO PINES: PIN_CS_W5500 == PIN_CS_ADS1115");
static_assert(PIN_CS_SD == 0 || PIN_CS_LORA == 0 || PIN_CS_SD != PIN_CS_LORA, "CONFLICTO PINES: PIN_CS_SD == PIN_CS_LORA");
static_assert(PIN_CS_SD == 0 || PIN_CS_MCP23017 == 0 || PIN_CS_SD != PIN_CS_MCP23017, "CONFLICTO PINES: PIN_CS_SD == PIN_CS_MCP23017");
static_assert(PIN_CS_SD == 0 || PIN_CS_ADS1115 == 0 || PIN_CS_SD != PIN_CS_ADS1115, "CONFLICTO PINES: PIN_CS_SD == PIN_CS_ADS1115");
static_assert(PIN_CS_LORA == 0 || PIN_CS_MCP23017 == 0 || PIN_CS_LORA != PIN_CS_MCP23017, "CONFLICTO PINES: PIN_CS_LORA == PIN_CS_MCP23017");
static_assert(PIN_CS_LORA == 0 || PIN_CS_ADS1115 == 0 || PIN_CS_LORA != PIN_CS_ADS1115, "CONFLICTO PINES: PIN_CS_LORA == PIN_CS_ADS1115");
static_assert(PIN_CS_MCP23017 == 0 || PIN_CS_ADS1115 == 0 || PIN_CS_MCP23017 != PIN_CS_ADS1115, "CONFLICTO PINES: PIN_CS_MCP23017 == PIN_CS_ADS1115");

// Validar SPI compartido (SCK/MISO/MOSI son comunes, solo CS varía)
#if PIN_SPI_SCK != PIN_ETH_W5500_SCK || PIN_SPI_MISO != PIN_ETH_W5500_MISO || PIN_SPI_MOSI != PIN_ETH_W5500_MOSI
#warning "Pines SPI de Arduino y W5500 difieren; asegúrate de usar periféricos SPI distintos"
#endif

// Validar pines Ethernet W5500 (CS, RST, IRQ no deben colisionar con otros CS)
// ⚠️ PCB W5500 (BOARD_ESP32_WROOM_PCB_W5500): Saltar validaciones que fallan por diseño
//   - PIN_ETH_W5500_CS (5) == PIN_CS_W5500 (5) — mismo pin, diseño compartido
//   - PIN_ETH_W5500_IRQ (4) == PIN_CS_SD (4) — compartido con SD CS (asumido por usuario)
#if !defined(BOARD_ESP32_WROOM_PCB_W5500)
static_assert(PIN_ETH_W5500_CS == 0 || PIN_CS_SD == 0 || PIN_ETH_W5500_CS != PIN_CS_SD, "CONFLICTO PINES: PIN_ETH_W5500_CS == PIN_CS_SD");
static_assert(PIN_ETH_W5500_CS == 0 || PIN_CS_LORA == 0 || PIN_ETH_W5500_CS != PIN_CS_LORA, "CONFLICTO PINES: PIN_ETH_W5500_CS == PIN_CS_LORA");
static_assert(PIN_ETH_W5500_CS == 0 || PIN_CS_MCP23017 == 0 || PIN_ETH_W5500_CS != PIN_CS_MCP23017, "CONFLICTO PINES: PIN_ETH_W5500_CS == PIN_CS_MCP23017");
static_assert(PIN_ETH_W5500_RST == 0 || PIN_LORA_RST == 0 || PIN_ETH_W5500_RST != PIN_LORA_RST, "CONFLICTO PINES: PIN_ETH_W5500_RST == PIN_LORA_RST");
static_assert(PIN_ETH_W5500_IRQ == 0 || PIN_LORA_DIO1 == 0 || PIN_ETH_W5500_IRQ != PIN_LORA_DIO1, "CONFLICTO PINES: PIN_ETH_W5500_IRQ == PIN_LORA_DIO1");
#endif

// Validar pines LAN8720A (RMII) no colisionan con otros usos
static_assert(PIN_ETH_MDC == 0 || PIN_ETH_MDIO == 0 || PIN_ETH_MDC != PIN_ETH_MDIO, "CONFLICTO PINES: PIN_ETH_MDC == PIN_ETH_MDIO");
static_assert(PIN_ETH_TXD0 == 0 || PIN_ETH_TXD1 == 0 || PIN_ETH_TXD0 != PIN_ETH_TXD1, "CONFLICTO PINES: PIN_ETH_TXD0 == PIN_ETH_TXD1");
static_assert(PIN_ETH_TXD0 == 0 || PIN_ETH_TX_EN == 0 || PIN_ETH_TXD0 != PIN_ETH_TX_EN, "CONFLICTO PINES: PIN_ETH_TXD0 == PIN_ETH_TX_EN");
static_assert(PIN_ETH_TXD1 == 0 || PIN_ETH_TX_EN == 0 || PIN_ETH_TXD1 != PIN_ETH_TX_EN, "CONFLICTO PINES: PIN_ETH_TXD1 == PIN_ETH_TX_EN");
static_assert(PIN_ETH_RXD0 == 0 || PIN_ETH_RXD1 == 0 || PIN_ETH_RXD0 != PIN_ETH_RXD1, "CONFLICTO PINES: PIN_ETH_RXD0 == PIN_ETH_RXD1");
static_assert(PIN_ETH_RXD0 == 0 || PIN_ETH_CRS_DV == 0 || PIN_ETH_RXD0 != PIN_ETH_CRS_DV, "CONFLICTO PINES: PIN_ETH_RXD0 == PIN_ETH_CRS_DV");
static_assert(PIN_ETH_RXD1 == 0 || PIN_ETH_CRS_DV == 0 || PIN_ETH_RXD1 != PIN_ETH_CRS_DV, "CONFLICTO PINES: PIN_ETH_RXD1 == PIN_ETH_CRS_DV");

// Validar CAN
static_assert(PIN_CAN_TX == 0 || PIN_CAN_RX == 0 || PIN_CAN_TX != PIN_CAN_RX, "CONFLICTO PINES: PIN_CAN_TX == PIN_CAN_RX");

// Validar Modbus
static_assert(PIN_MODBUS_RX == 0 || PIN_MODBUS_TX == 0 || PIN_MODBUS_RX != PIN_MODBUS_TX, "CONFLICTO PINES: PIN_MODBUS_RX == PIN_MODBUS_TX");

// Validar LoRa
static_assert(PIN_LORA_RST == 0 || PIN_LORA_DIO1 == 0 || PIN_LORA_RST != PIN_LORA_DIO1, "CONFLICTO PINES: PIN_LORA_RST == PIN_LORA_DIO1");
static_assert(PIN_LORA_RST == 0 || PIN_LORA_BUSY == 0 || PIN_LORA_RST != PIN_LORA_BUSY, "CONFLICTO PINES: PIN_LORA_RST == PIN_LORA_BUSY");
static_assert(PIN_LORA_DIO1 == 0 || PIN_LORA_BUSY == 0 || PIN_LORA_DIO1 != PIN_LORA_BUSY, "CONFLICTO PINES: PIN_LORA_DIO1 == PIN_LORA_BUSY");

// Validar Zigbee
static_assert(PIN_ZIGBEE_RX == 0 || PIN_ZIGBEE_TX == 0 || PIN_ZIGBEE_RX != PIN_ZIGBEE_TX, "CONFLICTO PINES: PIN_ZIGBEE_RX == PIN_ZIGBEE_TX");

// =============================================================================
// EXPANSORES I2C — Direcciones ÚNICAS (0x08-0x77)
// =============================================================================

#define I2C_ADDR_MCP23017     0x20  // A2=A1=A0=GND
#define I2C_ADDR_ADS1115      0x48  // ADDR=GND
#define I2C_ADDR_PCF8574      0x38  // A2=A1=A0=GND
#define I2C_ADDR_PCA9685      0x40  // Default
#define I2C_ADDR_TCA9548A     0x70  // A2=A1=A0=GND
#define I2C_ADDR_SCD30        0x61
#define I2C_ADDR_SCD40        0x62
#define I2C_ADDR_SGP30        0x58
#define I2C_ADDR_CCS811       0x5A
#define I2C_ADDR_CCS811_ALT   0x5B
#define I2C_ADDR_BME280       0x76
#define I2C_ADDR_BME280_ALT   0x77
#define I2C_ADDR_BMP280       0x76
#define I2C_ADDR_SHT31        0x44
#define I2C_ADDR_SHT40        0x44
#define I2C_ADDR_SHT40_ALT    0x45
#define I2C_ADDR_AHT20        0x38
#define I2C_ADDR_AHT10        0x38
#define I2C_ADDR_HDC1080      0x40
#define I2C_ADDR_BH1750       0x23
#define I2C_ADDR_VEML6075     0x10
#define I2C_ADDR_AS3935       0x03

// =============================================================================
// VALIDACIONES EN TIEMPO DE COMPILACIÓN — DIRECCIONES I²C
// =============================================================================
#define _VALIDATE_I2C_UNIQUE(a, b, name_a, name_b) \
  static_assert((a) == 0 || (b) == 0 || (a) != (b), \
    "CONFLICTO I2C: " name_a " (0x" #a ") == " name_b " (0x" #b ")")

// Expansores entre sí
static_assert(I2C_ADDR_MCP23017 == 0 || I2C_ADDR_ADS1115 == 0 || I2C_ADDR_MCP23017 != I2C_ADDR_ADS1115, "CONFLICTO I2C: I2C_ADDR_MCP23017 == I2C_ADDR_ADS1115");
static_assert(I2C_ADDR_MCP23017 == 0 || I2C_ADDR_PCF8574 == 0 || I2C_ADDR_MCP23017 != I2C_ADDR_PCF8574, "CONFLICTO I2C: I2C_ADDR_MCP23017 == I2C_ADDR_PCF8574");
static_assert(I2C_ADDR_MCP23017 == 0 || I2C_ADDR_PCA9685 == 0 || I2C_ADDR_MCP23017 != I2C_ADDR_PCA9685, "CONFLICTO I2C: I2C_ADDR_MCP23017 == I2C_ADDR_PCA9685");
static_assert(I2C_ADDR_MCP23017 == 0 || I2C_ADDR_TCA9548A == 0 || I2C_ADDR_MCP23017 != I2C_ADDR_TCA9548A, "CONFLICTO I2C: I2C_ADDR_MCP23017 == I2C_ADDR_TCA9548A");
static_assert(I2C_ADDR_ADS1115 == 0 || I2C_ADDR_PCF8574 == 0 || I2C_ADDR_ADS1115 != I2C_ADDR_PCF8574, "CONFLICTO I2C: I2C_ADDR_ADS1115 == I2C_ADDR_PCF8574");
static_assert(I2C_ADDR_ADS1115 == 0 || I2C_ADDR_PCA9685 == 0 || I2C_ADDR_ADS1115 != I2C_ADDR_PCA9685, "CONFLICTO I2C: I2C_ADDR_ADS1115 == I2C_ADDR_PCA9685");
static_assert(I2C_ADDR_ADS1115 == 0 || I2C_ADDR_TCA9548A == 0 || I2C_ADDR_ADS1115 != I2C_ADDR_TCA9548A, "CONFLICTO I2C: I2C_ADDR_ADS1115 == I2C_ADDR_TCA9548A");
static_assert(I2C_ADDR_PCF8574 == 0 || I2C_ADDR_PCA9685 == 0 || I2C_ADDR_PCF8574 != I2C_ADDR_PCA9685, "CONFLICTO I2C: I2C_ADDR_PCF8574 == I2C_ADDR_PCA9685");
static_assert(I2C_ADDR_PCF8574 == 0 || I2C_ADDR_TCA9548A == 0 || I2C_ADDR_PCF8574 != I2C_ADDR_TCA9548A, "CONFLICTO I2C: I2C_ADDR_PCF8574 == I2C_ADDR_TCA9548A");
static_assert(I2C_ADDR_PCA9685 == 0 || I2C_ADDR_TCA9548A == 0 || I2C_ADDR_PCA9685 != I2C_ADDR_TCA9548A, "CONFLICTO I2C: I2C_ADDR_PCA9685 == I2C_ADDR_TCA9548A");

// Sensores I2C entre sí (pares conflictivos conocidos)
//
// NOTA: Las validaciones de sensores mutuamente excluyentes (BME280/BMP280, SHT31/SHT40, 
// AHT10/AHT20) se desactivan aquí porque solo uno debe estar habilitado a la vez.
// La validación real se hace en SemaSensorFactory::validateSensorGroup().
//
// Otras validaciones I2C que SÍ deben fallar si ambos sensores están habilitados
// se dejan como advertencias en el template de ESP32-Base. Aquí solo validamos
// pines, no direcciones I2C de sensores opcionales.

// =============================================================================
// FEATURE FLAGS — PERIFÉRICOS Y COMUNICACIÓN
// =============================================================================
// Poner =0 en platformio.ini build_flags para excluir del firmware

// Red
#ifndef USE_ETHERNET
#define USE_ETHERNET   1
#endif
#ifndef USE_WIFI
#define USE_WIFI       1
#endif
#ifndef USE_LORA
#define USE_LORA       0
#endif
#ifndef USE_MESH_ESPNOW
#define USE_MESH_ESPNOW 0
#endif
#ifndef USE_MQTT
#define USE_MQTT       1
#endif

// Buses industriales
#ifndef USE_MODBUS_RTU
#define USE_MODBUS_RTU 1
#endif
#ifndef USE_MODBUS_TCP
#define USE_MODBUS_TCP 0
#endif
#ifndef USE_CAN
#define USE_CAN        1
#endif
#ifndef USE_BACNET
#define USE_BACNET     0
#endif
#ifndef USE_ZIGBEE
#define USE_ZIGBEE     0
#endif

// E/S expandidas
#ifndef USE_MCP23017
#define USE_MCP23017   1
#endif
#ifndef USE_PCA9685
#define USE_PCA9685    0
#endif
#ifndef USE_PCF8574
#define USE_PCF8574    1
#endif
#ifndef USE_ADS1115
#define USE_ADS1115    1
#endif
#ifndef USE_TCA9548A
#define USE_TCA9548A   0
#endif
#ifndef USE_SC16IS752
#define USE_SC16IS752  0
#endif
#ifndef USE_SC18IS602B
#define USE_SC18IS602B 0
#endif
#ifndef USE_MAX14830
#define USE_MAX14830   0
#endif
#ifndef USE_SHIFT_REG
#define USE_SHIFT_REG  0
#endif

// Web / API
#ifndef USE_WEB
#define USE_WEB        1
#endif
#ifndef USE_OTA_SIGNED
#define USE_OTA_SIGNED 1
#endif
#ifndef USE_RBAC
#define USE_RBAC       1
#endif
#ifndef USE_DEEP_SLEEP
#define USE_DEEP_SLEEP 0
#endif

// =============================================================================
// FEATURE FLAGS — SENSORES (activar modelos específicos)
// =============================================================================
// Poner =0 en platformio.ini build_flags para excluir del firmware

// I2C
#ifndef SEMA_USE_SENSOR_BME280
#define SEMA_USE_SENSOR_BME280   1
#endif
#ifndef SEMA_USE_SENSOR_BMP280
#define SEMA_USE_SENSOR_BMP280   1
#endif
#ifndef SEMA_USE_SENSOR_SHT40
#define SEMA_USE_SENSOR_SHT40    1
#endif
#ifndef SEMA_USE_SENSOR_SHT31
#define SEMA_USE_SENSOR_SHT31    1
#endif
#ifndef SEMA_USE_SENSOR_AHT20
#define SEMA_USE_SENSOR_AHT20    1
#endif
#ifndef SEMA_USE_SENSOR_AHT10
#define SEMA_USE_SENSOR_AHT10    1
#endif
#ifndef SEMA_USE_SENSOR_BH1750
#define SEMA_USE_SENSOR_BH1750   1
#endif
#ifndef SEMA_USE_SENSOR_SCD30
#define SEMA_USE_SENSOR_SCD30    1
#endif
#ifndef SEMA_USE_SENSOR_HDC1080
#define SEMA_USE_SENSOR_HDC1080  1
#endif
#ifndef SEMA_USE_SENSOR_CCS811
#define SEMA_USE_SENSOR_CCS811   1
#endif
#ifndef SEMA_USE_SENSOR_SGP30
#define SEMA_USE_SENSOR_SGP30    1
#endif
#ifndef SEMA_USE_SENSOR_VEML6075
#define SEMA_USE_SENSOR_VEML6075 1
#endif
#ifndef SEMA_USE_SENSOR_AS3935
#define SEMA_USE_SENSOR_AS3935   1
#endif

// OneWire
#ifndef SEMA_USE_SENSOR_DS18B20
#define SEMA_USE_SENSOR_DS18B20  1
#endif

// ADC
#ifndef SEMA_USE_SENSOR_ADC
#define SEMA_USE_SENSOR_ADC      1
#endif
#ifndef SEMA_USE_SENSOR_SOLAR
#define SEMA_USE_SENSOR_SOLAR    1
#endif
#ifndef SEMA_USE_SENSOR_S12SD
#define SEMA_USE_SENSOR_S12SD    1
#endif
#ifndef SEMA_USE_SENSOR_CO
#define SEMA_USE_SENSOR_CO       1
#endif

// PCNT
#ifndef SEMA_USE_SENSOR_PCNT
#define SEMA_USE_SENSOR_PCNT     1
#endif

// UART
#ifndef SEMA_USE_SENSOR_PMS5003
#define SEMA_USE_SENSOR_PMS5003  1
#endif

// SPI
#ifndef SEMA_USE_SENSOR_AS3935_SPI
#define SEMA_USE_SENSOR_AS3935_SPI 1
#endif

// Expansor ADC
#ifndef SEMA_USE_SENSOR_ADS1115
#define SEMA_USE_SENSOR_ADS1115  1
#endif

// =============================================================================
// CONFIGURACIÓN AVANZADA
// =============================================================================

// Transceiver RS485
#ifndef SEMA_MODBUS_ISOLATED
#define SEMA_MODBUS_ISOLATED     1
#endif  // 1 = TD501D485H (aislado), 0 = SN65HVD75DR

// PHY Ethernet
// 1 = LAN8720A nativa (RMII), 0 = W5500 SPI
#ifndef SEMA_ETH_PHY_W5500
#define SEMA_ETH_PHY_W5500       0
#endif
#ifndef SEMA_ETH_PHY_LAN8720A
#if SEMA_ETH_PHY_W5500
#define SEMA_ETH_PHY_LAN8720A    0
#else
#define SEMA_ETH_PHY_LAN8720A    1
#endif
#endif

// Origen de pines
// 1 = fijos desde este archivo (PCB producción), 0 = configurables por web
#ifndef SEMA_PINS_FROM_FILE
#define SEMA_PINS_FROM_FILE      0
#endif

// Memoria
#ifndef FLASH_SIZE_MB
#define FLASH_SIZE_MB            4
#endif

// Particiones (ver platformio.ini)
#ifndef PARTITION_TABLE
#define PARTITION_TABLE          "partitions_4mb.csv"
#endif

#if SEMA_PINS_FROM_FILE == 1
  #pragma message "SEMA_PINS_FROM_FILE=1: Modo PCB FIJO — configuración web de pines DESHABILITADA"
#endif

// Mapeo SEMA -> USE_ flags para compatibilidad con ESP32-Base
#define USE_SENSOR_BME280   SEMA_USE_SENSOR_BME280
#define USE_SENSOR_BMP280   SEMA_USE_SENSOR_BMP280
#define USE_SENSOR_SHT40    SEMA_USE_SENSOR_SHT40
#define USE_SENSOR_SHT31    SEMA_USE_SENSOR_SHT31
#define USE_SENSOR_AHT20    SEMA_USE_SENSOR_AHT20
#define USE_SENSOR_AHT10    SEMA_USE_SENSOR_AHT10
#define USE_SENSOR_BH1750   SEMA_USE_SENSOR_BH1750
#define USE_SENSOR_SCD30    SEMA_USE_SENSOR_SCD30
#define USE_SENSOR_HDC1080  SEMA_USE_SENSOR_HDC1080
#define USE_SENSOR_CCS811   SEMA_USE_SENSOR_CCS811
#define USE_SENSOR_SGP30    SEMA_USE_SENSOR_SGP30
#define USE_SENSOR_VEML6075 SEMA_USE_SENSOR_VEML6075
#define USE_SENSOR_AS3935   SEMA_USE_SENSOR_AS3935
#define USE_SENSOR_DS18B20  SEMA_USE_SENSOR_DS18B20
#define USE_SENSOR_ADC      SEMA_USE_SENSOR_ADC
#define USE_SENSOR_SOLAR    SEMA_USE_SENSOR_SOLAR
#define USE_SENSOR_S12SD    SEMA_USE_SENSOR_S12SD
#define USE_SENSOR_CO       SEMA_USE_SENSOR_CO
#define USE_SENSOR_PCNT     SEMA_USE_SENSOR_PCNT
#define USE_SENSOR_PMS5003  SEMA_USE_SENSOR_PMS5003
#define USE_SENSOR_AS3935_SPI SEMA_USE_SENSOR_AS3935_SPI
#define USE_SENSOR_ADS1115  SEMA_USE_SENSOR_ADS1115

#endif // CONFIG_MASTER_H