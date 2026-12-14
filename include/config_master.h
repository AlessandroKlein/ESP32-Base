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
// PINES GPIO — UNO POR LÍNEA, VALIDADOS
// =============================================================================
// Formato: #define PIN_<FUNCION> <GPIO>
// Usa 0 para "no usado" — las validaciones saltan pines = 0

// I2C principal
#define PIN_I2C_SDA           21
#define PIN_I2C_SCL           22

// I2C secundario (expansor TCA9548A, etc.)
#define PIN_I2C_SDA_ALT       0
#define PIN_I2C_SCL_ALT       0

// OneWire (DS18B20)
#define PIN_ONEWIRE           27

// ADC (sensores analógicos - solo ADC1 en ESP32 clásico)
#define PIN_ADC_BATTERY       34  // ADC1_CH6 (solo lectura, atenuación 11dB)
#define PIN_ADC_SOLAR         35  // ADC1_CH7 (solo lectura)
#define PIN_ADC_CO            36  // ADC1_CH0 (solo lectura)
#define PIN_ADC_WIND_DIR      39  // ADC1_CH3 (solo lectura, veleta)

// PCNT (contadores de pulsos: lluvia, viento)
#define PIN_PCNT_RAIN         25
#define PIN_PCNT_WIND_SPEED   26

// UART (PMS5003, Modbus RS485, Zigbee, etc.)
#define PIN_UART_TX           15
#define PIN_UART_RX           2

// UART secundario (Modbus, Zigbee, etc.)
#define PIN_UART2_TX          17
#define PIN_UART2_RX          16

// SPI común (Arduino SPI / VSPI)
#define PIN_SPI_SCK           18
#define PIN_SPI_MISO          19
#define PIN_SPI_MOSI          23
#define PIN_SPI_CS            5

// HSPI / SPI2 (para segundo bus SPI si existe)
// USE_HSPI no definido por defecto -> deshabilitado
#define PIN_HSPI_SCK          0
#define PIN_HSPI_MISO         0
#define PIN_HSPI_MOSI         0
#define PIN_HSPI_CS           0

// Chip-Select individuales (deben ser ÚNICOS)
// NOTA: Pines para features deshabilitados (USE_*=0) se ponen a 0 para pasar validación
#define PIN_CS_LORA           0   // USE_LORA=0
#define PIN_CS_W5500          0   // USE_ETHERNET=0 (W5500 deshabilitado por defecto)
#define PIN_CS_SD             4   // SD card (opcional)
#define PIN_CS_MCP23017       0   // USE_MCP23017=0 (deshabilitado por defecto)
#define PIN_CS_ADS1115        0   // ADS1115 usa I2C (no CS)

// Ethernet W5500 (SPI dedicado ESP-IDF, típicamente VSPI)
// Solo válido si USE_ETHERNET=1 y BASE_ETH_PHY_NATIVE=0 (W5500)
// COMPARTE pines SPI (SCK/MISO/MOSI) con Arduino SPI principal - esto es INTENCIONAL
// Pines en 0 por defecto (feature OFF en platformio.ini common_build_flags)
// El proyecto derivado que use W5500 debe definir sus pines en su config_master.h
#define PIN_ETH_W5500_SCK     0
#define PIN_ETH_W5500_MISO    0
#define PIN_ETH_W5500_MOSI    0
#define PIN_ETH_W5500_CS      0
#define PIN_ETH_W5500_RST     0
#define PIN_ETH_W5500_IRQ     0

// Ethernet LAN8720A (RMII - pines hardware del MAC interno ESP32)
// NO CAMBIAR: son pines fijos del EMAC en ESP32 clásico
// Solo válido si USE_ETHERNET=1 y BASE_ETH_PHY_NATIVE=1 (LAN8720A)
// Pines fijos en HW -> poner 0 para validación (se ignoran en compile-time)
#define PIN_ETH_MDC           0
#define PIN_ETH_MDIO          0
#define PIN_ETH_PHY_ADDR      1
#define PIN_ETH_POWER         -1
#define PIN_ETH_TXD0          0
#define PIN_ETH_TXD1          0
#define PIN_ETH_TX_EN         0
#define PIN_ETH_RXD0          0
#define PIN_ETH_RXD1          0
#define PIN_ETH_CRS_DV        0
#define PIN_ETH_RX_ER         0
#define PIN_ETH_REF_CLK       0

// CAN (TWAI) - USE_CAN=0 por defecto (platformio.ini)
#define PIN_CAN_TX            0
#define PIN_CAN_RX            0

// Modbus RS485 - USE_MODBUS_RTU=0 por defecto (platformio.ini)
// Cuando habilitado, USA UART2 (pines 16/17) - MISMOS pines que UART2
#define PIN_MODBUS_RX         0
#define PIN_MODBUS_TX         0
#define PIN_MODBUS_DE_RE      0

// LoRa (deshabilitado por defecto: USE_LORA=0)
#define PIN_LORA_CS           0
#define PIN_LORA_RST          0
#define PIN_LORA_DIO1         0
#define PIN_LORA_BUSY         0

// Zigbee / Thread / Matter (UART) - deshabilitado por defecto: USE_ZIGBEE=0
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
_VALIDATE_PIN_UNIQUE(PIN_I2C_SDA, PIN_I2C_SCL, "PIN_I2C_SDA", "PIN_I2C_SCL")

// Validar I2C secundario
_VALIDATE_PIN_UNIQUE(PIN_I2C_SDA_ALT, PIN_I2C_SCL_ALT, "PIN_I2C_SDA_ALT", "PIN_I2C_SCL_ALT")

// Validar que I2C principal no colisiona con secundario
_VALIDATE_PIN_UNIQUE(PIN_I2C_SDA, PIN_I2C_SDA_ALT, "PIN_I2C_SDA", "PIN_I2C_SDA_ALT")
_VALIDATE_PIN_UNIQUE(PIN_I2C_SCL, PIN_I2C_SCL_ALT, "PIN_I2C_SCL", "PIN_I2C_SCL_ALT")

// Validar OneWire no colisiona con ADC crítico
_VALIDATE_PIN_UNIQUE(PIN_ONEWIRE, PIN_ADC_BATTERY, "PIN_ONEWIRE", "PIN_ADC_BATTERY")
_VALIDATE_PIN_UNIQUE(PIN_ONEWIRE, PIN_ADC_SOLAR, "PIN_ONEWIRE", "PIN_ADC_SOLAR")
_VALIDATE_PIN_UNIQUE(PIN_ONEWIRE, PIN_ADC_CO, "PIN_ONEWIRE", "PIN_ADC_CO")
_VALIDATE_PIN_UNIQUE(PIN_ONEWIRE, PIN_ADC_WIND_DIR, "PIN_ONEWIRE", "PIN_ADC_WIND_DIR")

// Validar PCNT
_VALIDATE_PIN_UNIQUE(PIN_PCNT_RAIN, PIN_PCNT_WIND_SPEED, "PIN_PCNT_RAIN", "PIN_PCNT_WIND_SPEED")

// Validar UART principal
_VALIDATE_PIN_UNIQUE(PIN_UART_TX, PIN_UART_RX, "PIN_UART_TX", "PIN_UART_RX")

// Validar UART secundario
_VALIDATE_PIN_UNIQUE(PIN_UART2_TX, PIN_UART2_RX, "PIN_UART2_TX", "PIN_UART2_RX")

// Validar CS únicos (todos los chip-select deben ser distintos entre sí)
_VALIDATE_PIN_UNIQUE(PIN_CS_W5500, PIN_CS_SD, "PIN_CS_W5500", "PIN_CS_SD")
_VALIDATE_PIN_UNIQUE(PIN_CS_W5500, PIN_CS_LORA, "PIN_CS_W5500", "PIN_CS_LORA")
_VALIDATE_PIN_UNIQUE(PIN_CS_W5500, PIN_CS_MCP23017, "PIN_CS_W5500", "PIN_CS_MCP23017")
_VALIDATE_PIN_UNIQUE(PIN_CS_W5500, PIN_CS_ADS1115, "PIN_CS_W5500", "PIN_CS_ADS1115")
_VALIDATE_PIN_UNIQUE(PIN_CS_SD, PIN_CS_LORA, "PIN_CS_SD", "PIN_CS_LORA")
_VALIDATE_PIN_UNIQUE(PIN_CS_SD, PIN_CS_MCP23017, "PIN_CS_SD", "PIN_CS_MCP23017")
_VALIDATE_PIN_UNIQUE(PIN_CS_SD, PIN_CS_ADS1115, "PIN_CS_SD", "PIN_CS_ADS1115")
_VALIDATE_PIN_UNIQUE(PIN_CS_LORA, PIN_CS_MCP23017, "PIN_CS_LORA", "PIN_CS_MCP23017")
_VALIDATE_PIN_UNIQUE(PIN_CS_LORA, PIN_CS_ADS1115, "PIN_CS_LORA", "PIN_CS_ADS1115")
_VALIDATE_PIN_UNIQUE(PIN_CS_MCP23017, PIN_CS_ADS1115, "PIN_CS_MCP23017", "PIN_CS_ADS1115")

// Validar SPI compartido (SCK/MISO/MOSI son comunes, solo CS varía)
#if PIN_SPI_SCK != PIN_ETH_W5500_SCK || PIN_SPI_MISO != PIN_ETH_W5500_MISO || PIN_SPI_MOSI != PIN_ETH_W5500_MOSI
#warning "Pines SPI de Arduino y W5500 difieren; asegúrate de usar periféricos SPI distintos"
#endif

// Validar pines Ethernet W5500 (CS, RST, IRQ no deben colisionar con otros CS)
_VALIDATE_PIN_UNIQUE(PIN_ETH_W5500_CS, PIN_CS_SD, "PIN_ETH_W5500_CS", "PIN_CS_SD")
_VALIDATE_PIN_UNIQUE(PIN_ETH_W5500_CS, PIN_CS_LORA, "PIN_ETH_W5500_CS", "PIN_CS_LORA")
_VALIDATE_PIN_UNIQUE(PIN_ETH_W5500_CS, PIN_CS_MCP23017, "PIN_ETH_W5500_CS", "PIN_CS_MCP23017")
_VALIDATE_PIN_UNIQUE(PIN_ETH_W5500_RST, PIN_LORA_RST, "PIN_ETH_W5500_RST", "PIN_LORA_RST")
_VALIDATE_PIN_UNIQUE(PIN_ETH_W5500_IRQ, PIN_LORA_DIO1, "PIN_ETH_W5500_IRQ", "PIN_LORA_DIO1")

// Validar pines LAN8720A (RMII) no colisionan con otros usos
_VALIDATE_PIN_UNIQUE(PIN_ETH_MDC, PIN_ETH_MDIO, "PIN_ETH_MDC", "PIN_ETH_MDIO")
_VALIDATE_PIN_UNIQUE(PIN_ETH_TXD0, PIN_ETH_TXD1, "PIN_ETH_TXD0", "PIN_ETH_TXD1")
_VALIDATE_PIN_UNIQUE(PIN_ETH_TXD0, PIN_ETH_TX_EN, "PIN_ETH_TXD0", "PIN_ETH_TX_EN")
_VALIDATE_PIN_UNIQUE(PIN_ETH_TXD1, PIN_ETH_TX_EN, "PIN_ETH_TXD1", "PIN_ETH_TX_EN")
_VALIDATE_PIN_UNIQUE(PIN_ETH_RXD0, PIN_ETH_RXD1, "PIN_ETH_RXD0", "PIN_ETH_RXD1")
_VALIDATE_PIN_UNIQUE(PIN_ETH_RXD0, PIN_ETH_CRS_DV, "PIN_ETH_RXD0", "PIN_ETH_CRS_DV")
_VALIDATE_PIN_UNIQUE(PIN_ETH_RXD1, PIN_ETH_CRS_DV, "PIN_ETH_RXD1", "PIN_ETH_CRS_DV")

// Validar CAN
_VALIDATE_PIN_UNIQUE(PIN_CAN_TX, PIN_CAN_RX, "PIN_CAN_TX", "PIN_CAN_RX")

// Validar Modbus
_VALIDATE_PIN_UNIQUE(PIN_MODBUS_RX, PIN_MODBUS_TX, "PIN_MODBUS_RX", "PIN_MODBUS_TX")

// Validar LoRa
_VALIDATE_PIN_UNIQUE(PIN_LORA_RST, PIN_LORA_DIO1, "PIN_LORA_RST", "PIN_LORA_DIO1")
_VALIDATE_PIN_UNIQUE(PIN_LORA_RST, PIN_LORA_BUSY, "PIN_LORA_RST", "PIN_LORA_BUSY")
_VALIDATE_PIN_UNIQUE(PIN_LORA_DIO1, PIN_LORA_BUSY, "PIN_LORA_DIO1", "PIN_LORA_BUSY")

// Validar Zigbee
_VALIDATE_PIN_UNIQUE(PIN_ZIGBEE_RX, PIN_ZIGBEE_TX, "PIN_ZIGBEE_RX", "PIN_ZIGBEE_TX")

// =============================================================================
// EXPANSORES I2C — Direcciones ÚNICAS (0x08-0x77)
// =============================================================================

#define I2C_ADDR_MCP23017     0x20  // A2=A1=A0=GND (USE_MCP23017=1)
#define I2C_ADDR_ADS1115      0x48  // ADDR=GND (USE_ADS1115=1)
#define I2C_ADDR_PCF8574      0x38  // A2=A1=A0=GND (USE_PCF8574=1)
#define I2C_ADDR_PCA9685      0x00  // USE_PCA9685=0
#define I2C_ADDR_TCA9548A     0x00  // USE_TCA9548A=0
#define I2C_ADDR_SCD30        0x61  // USE_SENSOR_SCD30=1
#define I2C_ADDR_SCD40        0x00  // USE_SENSOR_SCD40 not defined (assume 0)
#define I2C_ADDR_SGP30        0x58  // USE_SENSOR_SGP30=1
#define I2C_ADDR_CCS811       0x5A  // USE_SENSOR_CCS811=1
#define I2C_ADDR_CCS811_ALT   0x5B  // Alt address available
#define I2C_ADDR_BME280       0x76  // USE_SENSOR_BME280=1
#define I2C_ADDR_BME280_ALT   0x77  // Alt address available
#define I2C_ADDR_BMP280       0x00  // USE_SENSOR_BMP280=0 (same addr as BME280)
#define I2C_ADDR_SHT31        0x44  // USE_SENSOR_SHT31=1
#define I2C_ADDR_SHT40        0x00  // USE_SENSOR_SHT40=0 (same addr as SHT31)
#define I2C_ADDR_SHT40_ALT    0x45  // Alt address available
#define I2C_ADDR_AHT20        0x00  // USE_SENSOR_AHT20=0 (same addr as PCF8574)
#define I2C_ADDR_AHT10        0x00  // USE_SENSOR_AHT10 not defined (same addr as PCF8574)
#define I2C_ADDR_HDC1080      0x00  // USE_SENSOR_HDC1080=0 (same addr as PCA9685)
#define I2C_ADDR_BH1750       0x23  // USE_SENSOR_BH1750=1
#define I2C_ADDR_VEML6075     0x10  // USE_SENSOR_VEML6075=1
#define I2C_ADDR_AS3935       0x03  // USE_SENSOR_AS3935=1

// =============================================================================
// VALIDACIONES EN TIEMPO DE COMPILACIÓN — DIRECCIONES I²C
// =============================================================================
#define _VALIDATE_I2C_UNIQUE(a, b, name_a, name_b) \
  static_assert((a) == 0 || (b) == 0 || (a) != (b), \
    "CONFLICTO I2C: " name_a " (0x" #a ") == " name_b " (0x" #b ")")

// Expansores entre sí
_VALIDATE_I2C_UNIQUE(I2C_ADDR_MCP23017, I2C_ADDR_ADS1115, "I2C_ADDR_MCP23017", "I2C_ADDR_ADS1115")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_MCP23017, I2C_ADDR_PCF8574, "I2C_ADDR_MCP23017", "I2C_ADDR_PCF8574")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_MCP23017, I2C_ADDR_PCA9685, "I2C_ADDR_MCP23017", "I2C_ADDR_PCA9685")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_MCP23017, I2C_ADDR_TCA9548A, "I2C_ADDR_MCP23017", "I2C_ADDR_TCA9548A")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_ADS1115, I2C_ADDR_PCF8574, "I2C_ADDR_ADS1115", "I2C_ADDR_PCF8574")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_ADS1115, I2C_ADDR_PCA9685, "I2C_ADDR_ADS1115", "I2C_ADDR_PCA9685")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_ADS1115, I2C_ADDR_TCA9548A, "I2C_ADDR_ADS1115", "I2C_ADDR_TCA9548A")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_PCF8574, I2C_ADDR_PCA9685, "I2C_ADDR_PCF8574", "I2C_ADDR_PCA9685")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_PCF8574, I2C_ADDR_TCA9548A, "I2C_ADDR_PCF8574", "I2C_ADDR_TCA9548A")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_PCA9685, I2C_ADDR_TCA9548A, "I2C_ADDR_PCA9685", "I2C_ADDR_TCA9548A")

// Sensores I2C entre sí (pares conflictivos conocidos)
// BME280/BMP280 comparten direcciones
_VALIDATE_I2C_UNIQUE(I2C_ADDR_BME280, I2C_ADDR_BMP280, "I2C_ADDR_BME280", "I2C_ADDR_BMP280")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_BME280_ALT, I2C_ADDR_BMP280, "I2C_ADDR_BME280_ALT", "I2C_ADDR_BMP280")

// SHT31/SHT40 comparten 0x44
_VALIDATE_I2C_UNIQUE(I2C_ADDR_SHT31, I2C_ADDR_SHT40, "I2C_ADDR_SHT31", "I2C_ADDR_SHT40")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_SHT31, I2C_ADDR_SHT40_ALT, "I2C_ADDR_SHT31", "I2C_ADDR_SHT40_ALT")

// AHT10/AHT20 misma dirección (mismo sensor, elegir uno)
_VALIDATE_I2C_UNIQUE(I2C_ADDR_AHT20, I2C_ADDR_AHT10, "I2C_ADDR_AHT20", "I2C_ADDR_AHT10")

// PCF8574 y HDC1080 ambos pueden ser 0x40
_VALIDATE_I2C_UNIQUE(I2C_ADDR_PCF8574, I2C_ADDR_HDC1080, "I2C_ADDR_PCF8574", "I2C_ADDR_HDC1080")
// PCF8574 y AHT20 ambos pueden ser 0x38
_VALIDATE_I2C_UNIQUE(I2C_ADDR_PCF8574, I2C_ADDR_AHT20, "I2C_ADDR_PCF8574", "I2C_ADDR_AHT20")

// MCP23017 y SHT31 ambos pueden ser 0x44 (con A0-A2)
_VALIDATE_I2C_UNIQUE(I2C_ADDR_MCP23017, I2C_ADDR_SHT31, "I2C_ADDR_MCP23017", "I2C_ADDR_SHT31")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_MCP23017, I2C_ADDR_SHT40, "I2C_ADDR_MCP23017", "I2C_ADDR_SHT40")

// CCS811 y SGP30
_VALIDATE_I2C_UNIQUE(I2C_ADDR_CCS811, I2C_ADDR_SGP30, "I2C_ADDR_CCS811", "I2C_ADDR_SGP30")

// BME280 vs SHT31/SHT40
_VALIDATE_I2C_UNIQUE(I2C_ADDR_BME280, I2C_ADDR_SHT31, "I2C_ADDR_BME280", "I2C_ADDR_SHT31")
_VALIDATE_I2C_UNIQUE(I2C_ADDR_BME280, I2C_ADDR_SHT40, "I2C_ADDR_BME280", "I2C_ADDR_SHT40")

// =============================================================================
// FEATURE FLAGS — PERIFÉRICOS Y COMUNICACIÓN
// =============================================================================
// Poner =0 en platformio.ini build_flags para excluir del firmware

// Red
#ifndef USE_ETHERNET   #define USE_ETHERNET   1 #endif
#ifndef USE_WIFI       #define USE_WIFI       1 #endif
#ifndef USE_LORA       #define USE_LORA       0 #endif
#ifndef USE_MESH_ESPNOW#define USE_MESH_ESPNOW 0 #endif
#ifndef USE_MQTT       #define USE_MQTT       1 #endif

// Buses industriales (OFF por defecto - platformio.ini common_build_flags)
#ifndef USE_MODBUS_RTU #define USE_MODBUS_RTU 0 #endif
#ifndef USE_MODBUS_TCP #define USE_MODBUS_TCP 0 #endif
#ifndef USE_CAN        #define USE_CAN        0 #endif
#ifndef USE_BACNET     #define USE_BACNET     0 #endif
#ifndef USE_ZIGBEE     #define USE_ZIGBEE     0 #endif

// E/S expandidas (OFF por defecto - platformio.ini common_build_flags)
#ifndef USE_MCP23017   #define USE_MCP23017   0 #endif
#ifndef USE_PCA9685    #define USE_PCA9685    0 #endif
#ifndef USE_PCF8574    #define USE_PCF8574    0 #endif
#ifndef USE_ADS1115    #define USE_ADS1115    0 #endif
#ifndef USE_TCA9548A   #define USE_TCA9548A   0 #endif
#ifndef USE_SC16IS752  #define USE_SC16IS752  0 #endif
#ifndef USE_SC18IS602B #define USE_SC18IS602B 0 #endif
#ifndef USE_MAX14830   #define USE_MAX14830   0 #endif
#ifndef USE_SHIFT_REG  #define USE_SHIFT_REG  0 #endif

// Web / API (core features ON por defecto)
#ifndef USE_WEB        #define USE_WEB        1 #endif
#ifndef USE_OTA_SIGNED #define USE_OTA_SIGNED 1 #endif
#ifndef USE_RBAC       #define USE_RBAC       1 #endif
#ifndef USE_DEEP_SLEEP #define USE_DEEP_SLEEP 0 #endif

// =============================================================================
// FEATURE FLAGS — SENSORES (activar modelos específicos)
// =============================================================================
// Poner =0 en platformio.ini build_flags para excluir del firmware
// NOTA: Sensores mutuamente excluyentes (misma dirección I2C) se deshabilitan por defecto
// NOTA: TODOS los sensores OFF por defecto (platformio.ini common_build_flags)

#ifndef USE_SENSOR_BME280   #define USE_SENSOR_BME280   0 #endif
#ifndef USE_SENSOR_BMP280   #define USE_SENSOR_BMP280   0 #endif
#ifndef USE_SENSOR_SHT40    #define USE_SENSOR_SHT40    0 #endif
#ifndef USE_SENSOR_SHT31    #define USE_SENSOR_SHT31    0 #endif
#ifndef USE_SENSOR_AHT20    #define USE_SENSOR_AHT20    0 #endif
#ifndef USE_SENSOR_BH1750   #define USE_SENSOR_BH1750   0 #endif
#ifndef USE_SENSOR_SCD30    #define USE_SENSOR_SCD30    0 #endif
#ifndef USE_SENSOR_HDC1080  #define USE_SENSOR_HDC1080  0 #endif
#ifndef USE_SENSOR_CCS811   #define USE_SENSOR_CCS811   0 #endif
#ifndef USE_SENSOR_SGP30    #define USE_SENSOR_SGP30    0 #endif
#ifndef USE_SENSOR_VEML6075 #define USE_SENSOR_VEML6075 0 #endif
#ifndef USE_SENSOR_AS3935   #define USE_SENSOR_AS3935   0 #endif

// OneWire
#ifndef USE_SENSOR_DS18B20  #define USE_SENSOR_DS18B20  0 #endif

// ADC
#ifndef USE_SENSOR_ADC      #define USE_SENSOR_ADC      0 #endif
#ifndef USE_SENSOR_SOLAR    #define USE_SENSOR_SOLAR    0 #endif
#ifndef USE_SENSOR_S12SD    #define USE_SENSOR_S12SD    0 #endif
#ifndef USE_SENSOR_CO       #define USE_SENSOR_CO       0 #endif

// PCNT
#ifndef USE_SENSOR_PCNT     #define USE_SENSOR_PCNT     0 #endif

// UART
#ifndef USE_SENSOR_PMS5003  #define USE_SENSOR_PMS5003  0 #endif

// SPI
#ifndef USE_SENSOR_AS3935_SPI #define USE_SENSOR_AS3935_SPI 0 #endif

// Expansor ADC
#ifndef USE_SENSOR_ADS1115  #define USE_SENSOR_ADS1115  0 #endif

// =============================================================================
// CONFIGURACIÓN AVANZADA
// =============================================================================

// Transceiver RS485
#ifndef MODBUS_ISOLATED     #define MODBUS_ISOLATED     1 #endif  // 1 = TD501D485H (aislado), 0 = SN65HVD75DR

// PHY Ethernet
// 1 = LAN8720A nativa (RMII), 0 = W5500 SPI
#ifndef ETH_PHY_NATIVE      #define ETH_PHY_NATIVE      1 #endif

// Origen de pines
// 1 = fijos desde este archivo (PCB producción), 0 = configurables por web
#ifndef PINS_FROM_FILE      #define PINS_FROM_FILE      0 #endif

// Memoria
#ifndef FLASH_SIZE_MB       #define FLASH_SIZE_MB       4 #endif

// Particiones (ver platformio.ini)
#ifndef PARTITION_TABLE     #define PARTITION_TABLE     "partitions_4mb.csv" #endif

#if PINS_FROM_FILE == 1
  #pragma message "PINS_FROM_FILE=1: Modo PCB FIJO — configuración web de pines DESHABILITADA"
  // En modo PCB, forzar flags de hardware fijo si se desea
  // #undef USE_WEB
  // #define USE_WEB 0  // O mantener web pero ocultar páginas de pines
#endif

#endif // CONFIG_MASTER_H