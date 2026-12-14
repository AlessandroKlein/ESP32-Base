// =============================================================================
// ESP32-Base — Hardware Profile (HwProfile.hpp)
// =============================================================================
// Defines board identity, capabilities, and default pins.
// board_config.h includes it via __has_include and its macros override defaults.
// The derived project MUST provide its own HwProfile.hpp.
// =============================================================================

#pragma once

// --- Board Identity (used in OTA filename, /api/v1/status, MQTT client_id) ---
#define BASE_BOARD_ID           "esp32doit-devkit-v1"
#define BASE_BOARD_NAME         "ESP32 DevKit V1 (DOIT)"

// --- Flash and RAM ---
#define BASE_FLASH_MB           4
#define BASE_PSRAM_MB           0

// --- Ethernet PHY ---
// 1 = LAN8720A native (RMII) - only classic ESP32 with EMAC
// 0 = W5500 SPI (compatible with all: ESP32, S2, S3, C3, C6, H2, P4)
#define BASE_NATIVE_ETH         1

// --- Network Features ---
#define BASE_USE_ETHERNET       1
#define BASE_USE_WIFI           1
#define BASE_USE_LORA           0
#define BASE_USE_MESH_ESPNOW    0
#define BASE_USE_MQTT           1

// --- Industrial Buses ---
#define BASE_USE_MODBUS         1
#define BASE_USE_MODBUS_TCP     0
#define BASE_USE_CAN            1
#define BASE_USE_BACNET         0
#define BASE_USE_ZIGBEE         0

// --- I2C/SPI Expanders ---
#define BASE_USE_MCP23017       1
#define BASE_USE_PCA9685        0
#define BASE_USE_PCF8574        1
#define BASE_USE_ADS1115        1
#define BASE_USE_TCA9548A       0
#define BASE_USE_SC16IS752      0
#define BASE_USE_SC18IS602B     0
#define BASE_USE_MAX14830       0
#define BASE_USE_SHIFT_REG      0

// --- Web / API ---
#define BASE_USE_WEB            1
#define BASE_USE_OTA_SIGNED     1
#define BASE_USE_RBAC           1
#define BASE_USE_DEEP_SLEEP     0

// --- I2C Sensors ---
#define BASE_USE_SENSOR_BME280   1
#define BASE_USE_SENSOR_BMP280   1
#define BASE_USE_SENSOR_SHT40    1
#define BASE_USE_SENSOR_SHT31    1
#define BASE_USE_SENSOR_AHT20    1
#define BASE_USE_SENSOR_BH1750   1
#define BASE_USE_SENSOR_SCD30    1
#define BASE_USE_SENSOR_HDC1080  1
#define BASE_USE_SENSOR_CCS811   1
#define BASE_USE_SENSOR_SGP30    1
#define BASE_USE_SENSOR_VEML6075 1
#define BASE_USE_SENSOR_AS3935   1

// --- OneWire Sensors ---
#define BASE_USE_SENSOR_DS18B20  1

// --- ADC Sensors ---
#define BASE_USE_SENSOR_ADC      1
#define BASE_USE_SENSOR_SOLAR    1
#define BASE_USE_SENSOR_S12SD    1
#define BASE_USE_SENSOR_CO       1

// --- PCNT Sensors ---
#define BASE_USE_SENSOR_PCNT     1

// --- UART Sensors ---
#define BASE_USE_SENSOR_PMS5003  1

// --- SPI Sensors ---
#define BASE_USE_SENSOR_AS3935_SPI 1

// --- ADC Expander ---
#define BASE_USE_SENSOR_ADS1115  1

// --- Advanced Configuration ---
#define BASE_MODBUS_ISOLATED     1      // 1 = TD501D485H (isolated), 0 = SN65HVD75DR
#define BASE_ETH_PHY_NATIVE      1      // 1 = LAN8720A (RMII), 0 = W5500 SPI
#define BASE_PINS_FROM_FILE      0      // 1 = fixed from config_master.h (PCB), 0 = web-configurable
#define BASE_FLASH_SIZE_MB       4
#define BASE_PARTITION_TABLE     "partitions_4mb.csv"

// --- Default Pins (can be overridden in config_master.h) ---
// Primary I2C
#define BASE_PIN_I2C_SDA        21
#define BASE_PIN_I2C_SCL        22

// Secondary I2C
#define BASE_PIN_I2C_SDA_ALT    0
#define BASE_PIN_I2C_SCL_ALT    0

// OneWire
#define BASE_PIN_ONEWIRE        27

// ADC (ADC1 only on classic ESP32: GPIOs 32-39)
#define BASE_PIN_ADC_BATTERY    34
#define BASE_PIN_ADC_SOLAR      35
#define BASE_PIN_ADC_CO         36
#define BASE_PIN_ADC_WIND_DIR   39

// PCNT
#define BASE_PIN_PCNT_RAIN      25
#define BASE_PIN_PCNT_WIND_SPEED 26

// Primary UART
#define BASE_PIN_UART_TX        15
#define BASE_PIN_UART_RX        2

// Secondary UART
#define BASE_PIN_UART2_TX       17
#define BASE_PIN_UART2_RX       16

// Common SPI (VSPI)
#define BASE_PIN_SPI_SCK        18
#define BASE_PIN_SPI_MISO       19
#define BASE_PIN_SPI_MOSI       23
#define BASE_PIN_SPI_CS         5

// Individual Chip-Selects
#define BASE_PIN_CS_LORA        10
#define BASE_PIN_CS_W5500       5
#define BASE_PIN_CS_SD          4
#define BASE_PIN_CS_MCP23017    15
#define BASE_PIN_CS_ADS1115     0

// Ethernet W5500 (dedicated SPI)
#define BASE_PIN_ETH_W5500_SCK  18
#define BASE_PIN_ETH_W5500_MISO 19
#define BASE_PIN_ETH_W5500_MOSI 23
#define BASE_PIN_ETH_W5500_CS   5
#define BASE_PIN_ETH_W5500_RST  14
#define BASE_PIN_ETH_W5500_IRQ  23

// Ethernet LAN8720A (RMII - fixed EMAC pins on classic ESP32)
#define BASE_PIN_ETH_MDC        23
#define BASE_PIN_ETH_MDIO       18
#define BASE_PIN_ETH_PHY_ADDR   1
#define BASE_PIN_ETH_POWER      -1
#define BASE_PIN_ETH_TXD0       19
#define BASE_PIN_ETH_TXD1       22
#define BASE_PIN_ETH_TX_EN      21
#define BASE_PIN_ETH_RXD0       25
#define BASE_PIN_ETH_RXD1       26
#define BASE_PIN_ETH_CRS_DV     27
#define BASE_PIN_ETH_RX_ER      13
#define BASE_PIN_ETH_REF_CLK    0

// CAN (TWAI)
#define BASE_PIN_CAN_TX         5
#define BASE_PIN_CAN_RX         4

// Modbus RS485
#define BASE_PIN_MODBUS_RX      16
#define BASE_PIN_MODBUS_TX      17
#define BASE_PIN_MODBUS_DE_RE   0

// LoRa
#define BASE_PIN_LORA_CS        10
#define BASE_PIN_LORA_RST       32
#define BASE_PIN_LORA_DIO1      26
#define BASE_PIN_LORA_BUSY      27

// Zigbee / Thread / Matter
#define BASE_PIN_ZIGBEE_RX      18
#define BASE_PIN_ZIGBEE_TX      19

// --- Default I2C Addresses ---
#define BASE_I2C_ADDR_MCP23017  0x20
#define BASE_I2C_ADDR_ADS1115   0x48
#define BASE_I2C_ADDR_PCF8574   0x38
#define BASE_I2C_ADDR_PCA9685   0x40
#define BASE_I2C_ADDR_TCA9548A  0x70
#define BASE_I2C_ADDR_SCD30     0x61
#define BASE_I2C_ADDR_SCD40     0x62
#define BASE_I2C_ADDR_SGP30     0x58
#define BASE_I2C_ADDR_CCS811    0x5A
#define BASE_I2C_ADDR_CCS811_ALT 0x5B
#define BASE_I2C_ADDR_BME280    0x76
#define BASE_I2C_ADDR_BME280_ALT 0x77
#define BASE_I2C_ADDR_BMP280    0x76
#define BASE_I2C_ADDR_SHT31     0x44
#define BASE_I2C_ADDR_SHT40     0x44
#define BASE_I2C_ADDR_SHT40_ALT 0x45
#define BASE_I2C_ADDR_AHT20     0x38
#define BASE_I2C_ADDR_AHT10     0x38
#define BASE_I2C_ADDR_HDC1080   0x40
#define BASE_I2C_ADDR_BH1750    0x23
#define BASE_I2C_ADDR_VEML6075  0x10
#define BASE_I2C_ADDR_AS3935    0x03