// =============================================================================
// ESP32-Base — Configuración Maestra de Hardware (TEMPLATE)
// =============================================================================
// Copia este archivo a `include/config_master.h` y adapta a tu hardware.
// VALIDACIONES EN TIEMPO DE COMPILACIÓN: errores claros si hay colisiones.
// =============================================================================

#pragma once

// --- Identificación del Proyecto ---
#define PROJECT_NAME        "MiProyecto"
#define PROJECT_VERSION     "1.0.0"
#define PROJECT_BOARD       "esp32doit-devkit-v1"  // Ver platformio.ini envs

// =============================================================================
// PINES - Validación de duplicados EN TIEMPO DE COMPILACIÓN
// =============================================================================

// I2C
#define PIN_I2C_SDA         21
#define PIN_I2C_SCL         22

// OneWire (DS18B20)
#define PIN_ONEWIRE         27

// ADC (sensores analógicos)
#define PIN_ADC_BATTERY     36
#define PIN_ADC_SOLAR       35
#define PIN_ADC_CO          34

// PCNT (contadores de pulsos: lluvia, viento)
#define PIN_PCNT_RAIN       25
#define PIN_PCNT_WIND_SPEED 36

// UART (PMS5003, etc.)
#define PIN_UART_TX         15
#define PIN_UART_RX         2

// SPI común (Arduino SPI)
#define PIN_SPI_SCK         18
#define PIN_SPI_MISO        19
#define PIN_SPI_MOSI        23
#define PIN_SPI_CS          5

// Chip-Select individuales (deben ser ÚNICOS)
#define PIN_CS_LORA         10
#define PIN_CS_W5500        5
#define PIN_CS_SD           4
#define PIN_CS_MCP23017     15

// Ethernet W5500 (SPI dedicado ESP-IDF)
#define PIN_ETH_W5500_SCK   18
#define PIN_ETH_W5500_MISO  19
#define PIN_ETH_W5500_MOSI  23
#define PIN_ETH_W5500_CS    5
#define PIN_ETH_W5500_RST   4
#define PIN_ETH_W5500_IRQ   33

// Ethernet LAN8720A (RMII - pines fijos del EMAC)
// NO CAMBIAR: son pines hardware del MAC interno ESP32
#define PIN_ETH_MDC         23
#define PIN_ETH_MDIO        18
#define PIN_ETH_PHY_ADDR    1
#define PIN_ETH_POWER       -1
#define PIN_ETH_TXD0        19
#define PIN_ETH_TXD1        22
#define PIN_ETH_TX_EN       21
#define PIN_ETH_RXD0        25
#define PIN_ETH_RXD1        26
#define PIN_ETH_CRS_DV      27
#define PIN_ETH_RX_ER       13
#define PIN_ETH_REF_CLK     0

// CAN (TWAI)
#define PIN_CAN_TX          5
#define PIN_CAN_RX          4

// Modbus RS485
#define PIN_MODBUS_RX       16
#define PIN_MODBUS_TX       17
#define PIN_MODBUS_DE_RE    0

// LoRa
#define PIN_LORA_RST        32
#define PIN_LORA_DIO1       26
#define PIN_LORA_BUSY       27

// Zigbee / Thread / Matter (UART)
#define PIN_ZIGBEE_RX       18
#define PIN_ZIGBEE_TX       19

// =============================================================================
// VALIDACIONES EN TIEMPO DE COMPILACIÓN
// =============================================================================

// Validar I2C
#if PIN_I2C_SDA == PIN_I2C_SCL
#error "PIN_I2C_SDA y PIN_I2C_SCL no pueden ser el mismo pin"
#endif

// Validar CS únicos (W5500, SD, LoRa, MCP23017)
#if PIN_CS_W5500 == PIN_CS_SD || PIN_CS_W5500 == PIN_CS_LORA || PIN_CS_W5500 == PIN_CS_MCP23017
#error "PIN_CS_W5500 colisiona con otro chip-select"
#endif
#if PIN_CS_SD == PIN_CS_LORA || PIN_CS_SD == PIN_CS_MCP23017
#error "PIN_CS_SD colisiona con otro chip-select"
#endif
#if PIN_CS_LORA == PIN_CS_MCP23017
#error "PIN_CS_LORA colisiona con PIN_CS_MCP23017"
#endif

// Validar SPI compartido (SCK/MISO/MOSI son comunes, solo CS varía)
#if PIN_SPI_SCK != PIN_ETH_W5500_SCK || PIN_SPI_MISO != PIN_ETH_W5500_MISO || PIN_SPI_MOSI != PIN_ETH_W5500_MOSI
#warning "Pines SPI de Arduino y W5500 difieren; asegúrate de usar periféricos SPI distintos"
#endif

// Validar pines UART
#if PIN_UART_TX == PIN_UART_RX
#error "PIN_UART_TX y PIN_UART_RX no pueden ser el mismo pin"
#endif

// Validar OneWire no colisiona con ADC crítico
#if PIN_ONEWIRE == PIN_ADC_BATTERY || PIN_ONEWIRE == PIN_ADC_SOLAR || PIN_ONEWIRE == PIN_ADC_CO
#error "PIN_ONEWIRE colisiona con un pin ADC"
#endif

// Validar PCNT no colisiona
#if PIN_PCNT_RAIN == PIN_PCNT_WIND_SPEED
#error "PIN_PCNT_RAIN y PIN_PCNT_WIND_SPEED no pueden ser el mismo pin"
#endif

// Validar CAN
#if PIN_CAN_TX == PIN_CAN_RX
#error "PIN_CAN_TX y PIN_CAN_RX no pueden ser el mismo pin"
#endif

// Validar Modbus
#if PIN_MODBUS_RX == PIN_MODBUS_TX
#error "PIN_MODBUS_RX y PIN_MODBUS_TX no pueden ser el mismo pin"
#endif

// Validar LoRa
#if PIN_LORA_RST == PIN_LORA_DIO1 || PIN_LORA_RST == PIN_LORA_BUSY || PIN_LORA_DIO1 == PIN_LORA_BUSY
#error "Pines LoRa (RST, DIO1, BUSY) no pueden colisionar"
#endif

// =============================================================================
// EXPANSORES I2C - Direcciones ÚNICAS (0x08-0x77)
// =============================================================================

#define MCP23017_ADDR       0x20  // A2=A1=A0=GND
#define ADS1115_ADDR        0x48  // ADDR=GND
#define PCF8574_ADDR        0x38  // A2=A1=A0=GND
#define PCA9685_ADDR        0x40  // Default
#define TCA9548A_ADDR       0x70  // A2=A1=A0=GND

// Validar direcciones I2C únicas
#if MCP23017_ADDR == ADS1115_ADDR || MCP23017_ADDR == PCF8574_ADDR || MCP23017_ADDR == PCA9685_ADDR || MCP23017_ADDR == TCA9548A_ADDR
#error "Dirección MCP23017 duplicada con otro expansor I2C"
#endif
#if ADS1115_ADDR == PCF8574_ADDR || ADS1115_ADDR == PCA9685_ADDR || ADS1115_ADDR == TCA9548A_ADDR
#error "Dirección ADS1115 duplicada con otro expansor I2C"
#endif
#if PCF8574_ADDR == PCA9685_ADDR || PCF8574_ADDR == TCA9548A_ADDR
#error "Dirección PCF8574 duplicada con otro expansor I2C"
#endif
#if PCA9685_ADDR == TCA9548A_ADDR
#error "Dirección PCA9685 duplicada con TCA9548A"
#endif

// =============================================================================
// FEATURE FLAGS (activar/desactivar módulos)
// =============================================================================

// Red
#define USE_ETHERNET        1
#define USE_WIFI            1
#define USE_LORA            0
#define USE_MESH_ESPNOW     0
#define USE_MQTT            1

// Buses industriales
#define USE_MODBUS_RTU      1
#define USE_MODBUS_TCP      0
#define USE_CAN             1
#define USE_BACNET          0
#define USE_ZIGBEE          0

// E/S expandidas
#define USE_MCP23017        1
#define USE_PCA9685         0
#define USE_PCF8574         1
#define USE_ADS1115         1
#define USE_TCA9548A        0
#define USE_SC16IS752       0
#define USE_SC18IS602B      0
#define USE_MAX14830        0
#define USE_SHIFT_REG       0

// Web / API
#define USE_WEB             1
#define USE_OTA_SIGNED      1
#define USE_RBAC            1
#define USE_DEEP_SLEEP      0

// =============================================================================
// CONFIGURACIÓN DE SENSORES (activar modelos específicos)
// =============================================================================

// I2C
#define USE_SENSOR_BME280   1
#define USE_SENSOR_SHT40    0
#define USE_SENSOR_SHT31    0
#define USE_SENSOR_BMP280   0
#define USE_SENSOR_BH1750   1
#define USE_SENSOR_AHT20    0
#define USE_SENSOR_VEML6075 0
#define USE_SENSOR_SCD30    0
#define USE_SENSOR_SGP30    0
#define USE_SENSOR_HDC1080  0
#define USE_SENSOR_CCS811   0

// OneWire
#define USE_SENSOR_DS18B20  1

// ADC
#define USE_SENSOR_ADC      1
#define USE_SENSOR_SOLAR    1
#define USE_SENSOR_S12SD    0
#define USE_SENSOR_CO       0

// PCNT
#define USE_SENSOR_PCNT     1

// UART
#define USE_SENSOR_PMS5003  0

// SPI
#define USE_SENSOR_AS3935   0

// Expansor ADC
#define USE_SENSOR_ADS1115  1

// =============================================================================
// CONFIGURACIÓN AVANZADA
// =============================================================================

// Transceiver RS485
#define MODBUS_ISOLATED     1  // 1 = TD501D485H (aislado), 0 = SN65HVD75DR

// PHY Ethernet
// 1 = LAN8720A nativa (RMII), 0 = W5500 SPI
#define ETH_PHY_NATIVE      1

// Origen de pines
// 1 = fijos desde este archivo (PCB producción), 0 = configurables por web
#define PINS_FROM_FILE      0

// Memoria
#define FLASH_SIZE_MB       4

// Particiones (ver platformio.ini)
#define PARTITION_TABLE     "partitions_4mb.csv"

#endif // CONFIG_MASTER_H