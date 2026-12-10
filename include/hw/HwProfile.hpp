#pragma once

// =============================================================================
// SEMA — Perfil de hardware (compile-time)
// =============================================================================
// Se selecciona mediante build_flags en platformio.ini. Es la única fuente de
// verdad del hardware: board, features, transceivers, origen de pines y bus SPI.
//
//   Board (variante de silicio):
//     -D BOARD_ESP32_WROOM        ESP32 clásico 4 MB (MAC Ethernet nativa, VSPI)
//     -D BOARD_ESP32_WROOM32U     ESP32-WROOM-32U 16 MB (PCB futura)
//     -D BOARD_ESP32_S3           ESP32-S3 8 MB (SPI FSPI, sin MAC nativa)
//     -D BOARD_ESP32_WROOM_W5500  ESP32 clásico 4 MB + W5500 SPI (PCB personalizada)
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
//     -D SEMA_PINS_FROM_FILE=1   → pines fijos de este archivo (PCB);
//                                  no configurables desde la web.
//     -D SEMA_PINS_FROM_FILE=0   → pines configurables en runtime (web).
// =============================================================================

#if !defined(BOARD_ESP32_WROOM) && !defined(BOARD_ESP32_S3) && !defined(BOARD_ESP32_WROOM32U) && !defined(BOARD_ESP32_WROOM_W5500)
#error "Define BOARD_ESP32_WROOM, BOARD_ESP32_WROOM32U, BOARD_ESP32_S3 o BOARD_ESP32_WROOM_W5500 en build_flags"
#endif

// --- Identidad de la board (para OTA / manifest) ---
#if defined(BOARD_ESP32_WROOM)
#define SEMA_BOARD_ID "esp32-wroom-4mb"
#define SEMA_FLASH_MB 4
#define SEMA_NATIVE_ETH 1
#elif defined(BOARD_ESP32_WROOM32U)
#define SEMA_BOARD_ID "esp32-wroom32u-16mb"
#define SEMA_FLASH_MB 16
#define SEMA_NATIVE_ETH 1
#elif defined(BOARD_ESP32_S3)
#define SEMA_BOARD_ID "esp32-s3-8mb"
#define SEMA_FLASH_MB 8
#define SEMA_NATIVE_ETH 0
#elif defined(BOARD_ESP32_WROOM_W5500)
#define SEMA_BOARD_ID "esp32-wroom-w5500-4mb"
#define SEMA_FLASH_MB 4
#define SEMA_NATIVE_ETH 0  // W5500 por SPI, no MAC nativa
#endif

#define SEMA_ON 1
#define SEMA_OFF 0

// --- Features (por defecto todas activas) ---
#ifndef SEMA_USE_ETHERNET
#define SEMA_USE_ETHERNET SEMA_ON
#endif
#ifndef SEMA_USE_LORA
#define SEMA_USE_LORA SEMA_ON
#endif
#ifndef SEMA_USE_MODBUS
#define SEMA_USE_MODBUS SEMA_ON
#endif
#ifndef SEMA_USE_CAN
#define SEMA_USE_CAN SEMA_ON
#endif
#ifndef SEMA_USE_ZIGBEE
#define SEMA_USE_ZIGBEE SEMA_ON
#endif
// Registro de desplazamiento en cascada (74HC595/74HC165). Beta: deshabilitado
// por defecto hasta completar su driver (cascada, niveles lógicos, etc.).
#ifndef SEMA_USE_SHIFT
#define SEMA_USE_SHIFT SEMA_OFF
#endif

// --- Features de sensores específicos (PCB personalizada) ---
#ifndef SEMA_USE_BME280
#define SEMA_USE_BME280 SEMA_ON
#endif
#ifndef SEMA_USE_BH1750
#define SEMA_USE_BH1750 SEMA_ON
#endif
#ifndef SEMA_USE_AHT20
#define SEMA_USE_AHT20 SEMA_ON
#endif
#ifndef SEMA_USE_DS18B20
#define SEMA_USE_DS18B20 SEMA_ON
#endif
#ifndef SEMA_USE_SHT40
#define SEMA_USE_SHT40 SEMA_ON
#endif
#ifndef SEMA_USE_MQ7
#define SEMA_USE_MQ7 SEMA_ON
#endif
#ifndef SEMA_USE_S12SD
#define SEMA_USE_S12SD SEMA_ON
#endif
#ifndef SEMA_USE_PMS5003
#define SEMA_USE_PMS5003 SEMA_ON
#endif
#ifndef SEMA_USE_WIND_SPEED
#define SEMA_USE_WIND_SPEED SEMA_ON
#endif
#ifndef SEMA_USE_WIND_DIR
#define SEMA_USE_WIND_DIR SEMA_ON
#endif
#ifndef SEMA_USE_RAIN
#define SEMA_USE_RAIN SEMA_ON
#endif

// --- Features de publicadores de servicios meteorológicos ---
#ifndef SEMA_USE_WUNDERGROUND
#define SEMA_USE_WUNDERGROUND SEMA_OFF
#endif
#ifndef SEMA_USE_WINDY
#define SEMA_USE_WINDY SEMA_OFF
#endif
#ifndef SEMA_USE_WEATHERCLOUD
#define SEMA_USE_WEATHERCLOUD SEMA_OFF
#endif
#ifndef SEMA_USE_OPENWEATHERMAP
#define SEMA_USE_OPENWEATHERMAP SEMA_OFF
#endif
#ifndef SEMA_USE_THINGSPEAK
#define SEMA_USE_THINGSPEAK SEMA_OFF
#endif
#ifndef SEMA_USE_BLYNK
#define SEMA_USE_BLYNK SEMA_OFF
#endif
#ifndef SEMA_USE_INFLUXDB
#define SEMA_USE_INFLUXDB SEMA_OFF
#endif

// --- Transceiver RS485 ---
#ifndef SEMA_MODBUS_ISOLATED
#define SEMA_MODBUS_ISOLATED SEMA_ON
#endif
#if SEMA_MODBUS_ISOLATED
#define SEMA_MODBUS_TRANSCEIVER "TD501D485H"   // aislado galvánicamente
#else
#define SEMA_MODBUS_TRANSCEIVER "SN65HVD75DR"  // sin aislamiento
#endif

// --- Origen de pines ---
#ifndef SEMA_PINS_FROM_FILE
#define SEMA_PINS_FROM_FILE SEMA_OFF
#endif

// Modo demo: muestra todas las páginas y genera valores ficticios dentro del
// rango estándar de cada magnitud (para probar la web sin sensores conectados).
#ifndef SEMA_DEMO
#define SEMA_DEMO SEMA_OFF
#endif

// =============================================================================
// Bus SPI y chip-select (CS)
// =============================================================================
// LoRa (RadioLib) usa el objeto SPI de Arduino (FSPI/VSPI). El W5500 usa el
// driver ESP-IDF en un periférico SPI distinto (para no chocar con RadioLib).
// Cada módulo se selecciona con su propio CS.

// --- LoRa (bus SPI de Arduino) ---
#if defined(BOARD_ESP32_S3)
#define SEMA_SPI_SCK 12
#define SEMA_SPI_MISO 13
#define SEMA_SPI_MOSI 11
#define SEMA_SPI_CS 10
#elif defined(BOARD_ESP32_WROOM_W5500)
// PCB personalizada: VSPI compartido (W5500 usa driver ESP-IDF en HSPI, LoRa usa VSPI Arduino)
// LoRa en VSPI: SCK=18, MISO=19, MOSI=23, CS=5 (configurable)
// W5500 en HSPI (SPI2_HOST): SCK=14, MISO=12, MOSI=13, CS=15
#define SEMA_SPI_SCK 18
#define SEMA_SPI_MISO 19
#define SEMA_SPI_MOSI 23
#define SEMA_SPI_CS 5
#else  // WROOM / WROOM32U (VSPI → pines libres para no chocar con Ethernet RMII)
#define SEMA_SPI_SCK 14
#define SEMA_SPI_MISO 12
#define SEMA_SPI_MOSI 15
#define SEMA_SPI_CS 5
#endif

// --- Chip-select de cada dispositivo ---
#define SEMA_CS_LORA 5
#if defined(BOARD_ESP32_WROOM_W5500)
#define SEMA_CS_ETHERNET_W5500 15
#else
#define SEMA_CS_ETHERNET_W5500 5
#endif

// --- MicroSD (SPI, no SDMMC) ---
// Los pines SDMMC del ESP32 están compartidos con otras salidas; la microSD se
// conecta por el bus SPI (SEMA_SPI_MOSI/MISO/SCK) con su propio chip-select.
#if defined(BOARD_ESP32_S3)
#define SEMA_PIN_SD_CS 4
#else  // WROOM / WROOM32U / WROOM_W5500
#define SEMA_PIN_SD_CS 4
#endif

// --- W5500 (driver ESP-IDF, periférico SPI dedicado) ---
#if defined(BOARD_ESP32_S3)
#define SEMA_ETH_SPI_HOST 2          // SPI3_HOST (HSPI), separado del SPI de Arduino
#define SEMA_ETH_SPI_SCK 18
#define SEMA_ETH_SPI_MISO 19
#define SEMA_ETH_SPI_MOSI 21
#elif defined(BOARD_ESP32_WROOM_W5500)
// PCB personalizada: W5500 en HSPI (SPI2_HOST), pines fijos de la PCB
#define SEMA_ETH_SPI_HOST 1          // SPI2_HOST (HSPI)
#define SEMA_ETH_SPI_SCK 14
#define SEMA_ETH_SPI_MISO 12
#define SEMA_ETH_SPI_MOSI 13
#else
#define SEMA_ETH_SPI_HOST 1          // SPI2_HOST (no usado: WROOM usa LAN8720A)
#define SEMA_ETH_SPI_SCK 14
#define SEMA_ETH_SPI_MISO 12
#define SEMA_ETH_SPI_MOSI 13
#endif

// =============================================================================
// Pines fijos (se usan sólo cuando SEMA_PINS_FROM_FILE == 1)
// =============================================================================
#if defined(BOARD_ESP32_WROOM_W5500)
// --- PCB Personalizada W5500 (usuario) ---
// I²C compartido
#define SEMA_PIN_I2C_SDA 21
#define SEMA_PIN_I2C_SCL 22

// 1-Wire: DS18B20 en GPIO27 (RTC GPIO, seguro con WiFi)
#define SEMA_PIN_ONEWIRE 27

// ADC sensores (GPIO34, GPIO35 son ADC1, input-only, seguros con WiFi)
#define SEMA_PIN_MQ7_ADC 34      // MQ-7 (CO) - ADC1_CH6
#define SEMA_PIN_S12SD_ADC 35    // S12SD (UV analógico) - ADC1_CH7

// UART: PMS5003
#define SEMA_PIN_PMS5003_RX 15   // GPIO15 (RX) con divisor resistivo
#define SEMA_PIN_PMS5003_TX 2    // GPIO2 (TX) con pull-up a 3.3V
#define SEMA_PIN_PMS5003_RESET 2 // Reset compartido con TX (GPIO2)

// PCNT: Viento y lluvia
#define SEMA_PIN_WIND_SPEED 36   // WH-SP-WS01 (velocidad) - GPIO36 (ADC1_CH0, input-only)
#define SEMA_PIN_WIND_DIR 26     // WH-SP-WD (dirección) - ADC2_CH9
#define SEMA_PIN_RAIN 25         // WH-SP-RG (pluviómetro) - ADC2_CH8

// Ethernet W5500 (HSPI / SPI2_HOST)
#define SEMA_PIN_ETH_W5500_CS 15
#define SEMA_PIN_ETH_W5500_RST -1
#define SEMA_PIN_ETH_W5500_IRQ 4

// MicroSD (VSPI compartido con LoRa)
#define SEMA_PIN_SD_CS 4

// LoRa (VSPI / SPI3_HOST - Arduino SPI)
#define SEMA_PIN_LORA_CS 5
#define SEMA_PIN_LORA_RST 32
#define SEMA_PIN_LORA_DIO1 26
#define SEMA_PIN_LORA_BUSY 27

#else
// --- Perfiles genéricos / por defecto ---
#define SEMA_PIN_CAN_TX 5
#define SEMA_PIN_CAN_RX 4

#define SEMA_PIN_MODBUS_RX 16
#define SEMA_PIN_MODBUS_TX 17
#define SEMA_PIN_MODBUS_DERE 0

#define SEMA_PIN_ZIGBEE_RX 18
#define SEMA_PIN_ZIGBEE_TX 19

#define SEMA_PIN_LORA_RST 32
#define SEMA_PIN_LORA_DIO1 26
#define SEMA_PIN_LORA_BUSY 27
#endif

// =============================================================================
// Ethernet LAN8720A (RMII) — pines oficiales Espressif para ESP32 WROOM
// =============================================================================
// MDC y MDIO son configurables por software (ETH.begin). El resto son fijos del
// MAC EMAC interno del ESP32 y NO se pueden reasignar.
#define SEMA_PIN_ETH_MDC 23      // IO23_RMII_MDC
#define SEMA_PIN_ETH_MDIO 18     // IO18_RMII_MDIO
#define SEMA_PIN_ETH_PHY_ADDR 1
#define SEMA_PIN_ETH_POWER -1
// Fijos RMII (hardware EMAC, solo informativo):
#define SEMA_PIN_ETH_TXD0 19     // IO19_RMII_EMAC_TXD0
#define SEMA_PIN_ETH_TXD1 22     // IO22_RMII_EMAC_TXD1
#define SEMA_PIN_ETH_TX_EN 21    // IO21_RMII_EMAC_TX_EN
#define SEMA_PIN_ETH_RXD0 25     // IO25_RMII_EMAC_RXD0
#define SEMA_PIN_ETH_RXD1 26     // IO26_RMII_EMAC_RXD1
#define SEMA_PIN_ETH_CRS_DV 27   // IO27_RMII_EMAC_CRS_DV
#define SEMA_PIN_ETH_RX_ER 13    // IO13_RMII_EMAC_RX_ER
#define SEMA_PIN_ETH_REF_CLK 0   // IO0_RMII_EMAC_REF_CLK (50 MHz, GPIO0_IN)

#define SEMA_PIN_ETH_W5500_RST -1
#define SEMA_PIN_ETH_W5500_IRQ 4
