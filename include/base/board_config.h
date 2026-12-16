#pragma once

// =============================================================================
// ESP32-Base — Board Configuration (defaults with #ifndef)
// =============================================================================
// The base does not impose hardware. If the consumer project defines its own
// "hw/HwProfile.hpp" (board identity, pins, features) and/or "core/Version.hpp"
// (version macros), they are included and their macros take precedence.
// PlatformIO 6.2 clones the build environment for each library, but the project
// CPPPATH is not reliably propagated. Base's library.json therefore adds
// -I$PROJECT_DIR/include to its own build flags for consumer header discovery.
//
//   -D BASE_USE_* / BASE_BOARD_* in build_flags override the neutral defaults.
// =============================================================================

#if defined(__has_include)
#  if __has_include("hw/HwProfile.hpp")
#    include "hw/HwProfile.hpp"
#  endif
#  if __has_include("core/Version.hpp")
#    include "core/Version.hpp"
#  endif
#  if __has_include("sdkconfig.h")
#    include "sdkconfig.h"  // CONFIG_IDF_TARGET_ESP32* (detección de chip)
#  endif
#endif

// --- Board Identity ---
#ifndef BASE_BOARD_ID
#define BASE_BOARD_ID "base-unknown"
#endif
#ifndef BASE_FLASH_MB
#define BASE_FLASH_MB 4
#endif
// PHY selectors are numeric: defining only W5500=1 must not also enable LAN8720A.
#ifndef BASE_ETH_PHY_LAN8720A
#  ifndef BASE_ETH_PHY_W5500
#    define BASE_ETH_PHY_LAN8720A 1
#  else
#    define BASE_ETH_PHY_LAN8720A 0
#  endif
#endif
#ifndef BASE_ETH_PHY_W5500
#define BASE_ETH_PHY_W5500 0
#endif

#if !defined(BASE_NATIVE_ETH) && ((BASE_ETH_PHY_LAN8720A + BASE_ETH_PHY_W5500) != 1)
#error "Select exactly one Ethernet PHY"
#endif

#ifndef BASE_NATIVE_ETH
#  if BASE_ETH_PHY_LAN8720A
#    define BASE_NATIVE_ETH 1
#  elif BASE_ETH_PHY_W5500
#    define BASE_NATIVE_ETH 0
#  endif
#endif

#ifndef BASE_ON
#define BASE_ON 1
#endif
#ifndef BASE_OFF
#define BASE_OFF 0
#endif

// --- Features (defaults disabled in base; project enables them) ---
#ifndef BASE_USE_ETHERNET
#define BASE_USE_ETHERNET BASE_OFF
#endif
#ifndef BASE_USE_LORA
#define BASE_USE_LORA BASE_OFF
#endif
#ifndef BASE_USE_MODBUS
#define BASE_USE_MODBUS BASE_OFF
#endif
#ifndef BASE_USE_CAN
#define BASE_USE_CAN BASE_OFF
#endif
#ifndef BASE_USE_ZIGBEE
#define BASE_USE_ZIGBEE BASE_OFF
#endif
#ifndef BASE_USE_SHIFT
#define BASE_USE_SHIFT BASE_OFF
#endif
#ifndef BASE_USE_MCP23S17
#define BASE_USE_MCP23S17 BASE_OFF
#endif
#ifndef BASE_USE_PCA9685
#define BASE_USE_PCA9685 BASE_OFF
#endif
#ifndef BASE_USE_PCF8574
#define BASE_USE_PCF8574 BASE_OFF
#endif
#ifndef BASE_USE_SC16IS752
#define BASE_USE_SC16IS752 BASE_OFF
#endif
#ifndef BASE_USE_SC18IS602B
#define BASE_USE_SC18IS602B BASE_OFF
#endif
#ifndef BASE_USE_MAX14830
#define BASE_USE_MAX14830 BASE_OFF
#endif
#ifndef BASE_USE_TCA9548A
#define BASE_USE_TCA9548A BASE_OFF
#endif
#ifndef BASE_USE_ADS1115
#define BASE_USE_ADS1115 BASE_OFF
#endif
#ifndef BASE_USE_MODBUS_TCP
#define BASE_USE_MODBUS_TCP BASE_OFF
#endif
#ifndef BASE_USE_BACNET
#define BASE_USE_BACNET BASE_OFF
#endif
#ifndef BASE_USE_MESH_ESPNOW
#define BASE_USE_MESH_ESPNOW BASE_OFF
#endif
#ifndef BASE_USE_WEB
#define BASE_USE_WEB BASE_ON
#endif

// --- RTC SPI ---
#ifndef BASE_USE_RTC_DS3234
#define BASE_USE_RTC_DS3234 BASE_OFF
#endif
#ifndef BASE_USE_RTC_PCF2129
#define BASE_USE_RTC_PCF2129 BASE_OFF
#endif
#ifndef BASE_USE_RTC_DS1305
#define BASE_USE_RTC_DS1305 BASE_OFF
#endif
#ifndef BASE_USE_RTC_DS1302
#define BASE_USE_RTC_DS1302 BASE_OFF
#endif

// --- RTC I2C ---
#ifndef BASE_USE_RTC_DS3231
#define BASE_USE_RTC_DS3231 BASE_OFF
#endif

// --- ADC SPI ---
#ifndef BASE_USE_MCP3008
#define BASE_USE_MCP3008 BASE_OFF
#endif
#ifndef BASE_USE_MCP3208
#define BASE_USE_MCP3208 BASE_OFF
#endif

// --- Extensiones a existentes ---
#ifndef BASE_USE_74HC165_CASCADE
#define BASE_USE_74HC165_CASCADE BASE_OFF
#endif
#ifndef BASE_USE_MCP23S17_IRQ
#define BASE_USE_MCP23S17_IRQ BASE_OFF
#endif

// --- Sensor flags (defaults disabled in base; project enables them) ---
#ifndef BASE_USE_SENSOR_BME280
#define BASE_USE_SENSOR_BME280 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_SHT40
#define BASE_USE_SENSOR_SHT40 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_SHT31
#define BASE_USE_SENSOR_SHT31 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_BMP280
#define BASE_USE_SENSOR_BMP280 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_DS18B20
#define BASE_USE_SENSOR_DS18B20 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_BH1750
#define BASE_USE_SENSOR_BH1750 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_AHT20
#define BASE_USE_SENSOR_AHT20 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_ADC
#define BASE_USE_SENSOR_ADC BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_PCNT
#define BASE_USE_SENSOR_PCNT BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_VEML6075
#define BASE_USE_SENSOR_VEML6075 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_SCD30
#define BASE_USE_SENSOR_SCD30 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_SGP30
#define BASE_USE_SENSOR_SGP30 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_PMS5003
#define BASE_USE_SENSOR_PMS5003 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_AS3935
#define BASE_USE_SENSOR_AS3935 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_ADS1115
#define BASE_USE_SENSOR_ADS1115 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_CO
#define BASE_USE_SENSOR_CO BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_SOLAR
#define BASE_USE_SENSOR_SOLAR BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_S12SD
#define BASE_USE_SENSOR_S12SD BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_CCS811
#define BASE_USE_SENSOR_CCS811 BASE_OFF
#endif
#ifndef BASE_USE_SENSOR_HDC1080
#define BASE_USE_SENSOR_HDC1080 BASE_OFF
#endif

// --- Transceiver RS485 ---
#ifndef BASE_MODBUS_ISOLATED
#define BASE_MODBUS_ISOLATED BASE_ON
#endif
#ifndef BASE_MODBUS_TRANSCEIVER
#define BASE_MODBUS_TRANSCEIVER "generic"
#endif

// --- Pin source / demo ---
#ifndef BASE_PINS_FROM_FILE
#define BASE_PINS_FROM_FILE BASE_OFF
#endif
#ifndef BASE_DEMO
#define BASE_DEMO BASE_OFF
#endif

// --- SPI Bus (Arduino) ---
#ifndef BASE_SPI_SCK
#define BASE_SPI_SCK 18
#endif
#ifndef BASE_SPI_MISO
#define BASE_SPI_MISO 19
#endif
#ifndef BASE_SPI_MOSI
#define BASE_SPI_MOSI 23
#endif
#ifndef BASE_SPI_CS
#define BASE_SPI_CS 5
#endif

// --- Chip-select per device ---
#ifndef BASE_CS_LORA
#define BASE_CS_LORA 10
#endif
#ifndef BASE_CS_ETHERNET_W5500
#define BASE_CS_ETHERNET_W5500 5
#endif
#ifndef BASE_PIN_SD_CS
#define BASE_PIN_SD_CS 4
#endif

// --- W5500 (ESP-IDF driver, dedicated SPI) ---
#ifndef BASE_ETH_SPI_HOST
#define BASE_ETH_SPI_HOST 2
#endif
#ifndef BASE_ETH_SPI_SCK
#define BASE_ETH_SPI_SCK 18
#endif
#ifndef BASE_ETH_SPI_MISO
#define BASE_ETH_SPI_MISO 19
#endif
#ifndef BASE_ETH_SPI_MOSI
#define BASE_ETH_SPI_MOSI 21
#endif

// --- Fixed pins (only BASE_PINS_FROM_FILE == 1) ---
#ifndef BASE_PIN_CAN_TX
#define BASE_PIN_CAN_TX 5
#endif
#ifndef BASE_PIN_CAN_RX
#define BASE_PIN_CAN_RX 4
#endif
#ifndef BASE_PIN_MODBUS_RX
#define BASE_PIN_MODBUS_RX 16
#endif
#ifndef BASE_PIN_MODBUS_TX
#define BASE_PIN_MODBUS_TX 17
#endif
#ifndef BASE_PIN_MODBUS_DERE
#define BASE_PIN_MODBUS_DERE 0
#endif
#ifndef BASE_PIN_ZIGBEE_RX
#define BASE_PIN_ZIGBEE_RX 18
#endif
#ifndef BASE_PIN_ZIGBEE_TX
#define BASE_PIN_ZIGBEE_TX 19
#endif
#ifndef BASE_PIN_LORA_RST
#define BASE_PIN_LORA_RST 32
#endif
#ifndef BASE_PIN_LORA_DIO1
#define BASE_PIN_LORA_DIO1 26
#endif
#ifndef BASE_PIN_LORA_BUSY
#define BASE_PIN_LORA_BUSY 27
#endif

// --- Ethernet LAN8720A (RMII) ---
#ifndef BASE_PIN_ETH_MDC
#define BASE_PIN_ETH_MDC 23
#endif
#ifndef BASE_PIN_ETH_MDIO
#define BASE_PIN_ETH_MDIO 18
#endif
#ifndef BASE_PIN_ETH_PHY_ADDR
#define BASE_PIN_ETH_PHY_ADDR 1
#endif
#ifndef BASE_PIN_ETH_POWER
#define BASE_PIN_ETH_POWER -1
#endif
#ifndef BASE_PIN_ETH_TXD0
#define BASE_PIN_ETH_TXD0 19
#endif
#ifndef BASE_PIN_ETH_TXD1
#define BASE_PIN_ETH_TXD1 22
#endif
#ifndef BASE_PIN_ETH_TX_EN
#define BASE_PIN_ETH_TX_EN 21
#endif
#ifndef BASE_PIN_ETH_RXD0
#define BASE_PIN_ETH_RXD0 25
#endif
#ifndef BASE_PIN_ETH_RXD1
#define BASE_PIN_ETH_RXD1 26
#endif
#ifndef BASE_PIN_ETH_CRS_DV
#define BASE_PIN_ETH_CRS_DV 27
#endif
#ifndef BASE_PIN_ETH_RX_ER
#define BASE_PIN_ETH_RX_ER 13
#endif
#ifndef BASE_PIN_ETH_REF_CLK
#define BASE_PIN_ETH_REF_CLK 0
#endif
#ifndef BASE_PIN_ETH_W5500_RST
#define BASE_PIN_ETH_W5500_RST -1
#endif
#ifndef BASE_PIN_ETH_W5500_IRQ
#define BASE_PIN_ETH_W5500_IRQ 4
#endif

// --- Version (overridden by core/Version.hpp if project defines it) ---
#ifndef BASE_FW_VERSION
#define BASE_FW_VERSION "0.14.1"
#endif
#ifndef BASE_HW_VERSION
#define BASE_HW_VERSION "rev0"
#endif
#ifndef BASE_CONFIG_SCHEMA_VERSION
#define BASE_CONFIG_SCHEMA_VERSION 1
#endif
#ifndef BASE_PROTOCOL_VERSION
#define BASE_PROTOCOL_VERSION 1
#endif
