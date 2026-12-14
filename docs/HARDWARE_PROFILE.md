# Hardware Profile — Referencia de Perfil de Hardware

> **Archivo real:** `../include/hw/HwProfile.hpp`

---

## Propósito

Define la identidad de la board, capacidades y pines por defecto. `board_config.h` lo incluye via `__has_include` y sus macros ganan sobre los defaults.

---

## Estructura

### 1. Identidad de la Board
```cpp
#define BASE_BOARD_ID           "esp32doit-devkit-v1"
#define BASE_BOARD_NAME         "ESP32 DevKit V1 (DOIT)"
#define BASE_FLASH_MB           4
#define BASE_PSRAM_MB           0
```

### 2. Ethernet PHY
```cpp
// 1 = LAN8720A nativa (RMII) - solo ESP32 clásico
// 0 = W5500 SPI (compatible con todos)
#define BASE_NATIVE_ETH         1
```

### 3. Feature Flags
```cpp
#define BASE_USE_ETHERNET       1
#define BASE_USE_WIFI           1
#define BASE_USE_LORA           0
#define BASE_USE_MESH_ESPNOW    0
#define BASE_USE_MQTT           1
#define BASE_USE_MODBUS         1
#define BASE_USE_CAN            1
#define BASE_USE_WEB            1
#define BASE_USE_OTA_SIGNED     1
#define BASE_USE_RBAC           1
```

### 4. Pines por Defecto
```cpp
#define BASE_PIN_I2C_SDA        21
#define BASE_PIN_I2C_SCL        22
#define BASE_PIN_ONEWIRE        27
#define BASE_PIN_UART_TX        15
#define BASE_PIN_UART_RX        2
#define BASE_PIN_SPI_SCK        18
#define BASE_PIN_SPI_MISO       19
#define BASE_PIN_SPI_MOSI       23
#define BASE_PIN_SPI_CS         5
```

### 5. Direcciones I2C
```cpp
#define BASE_I2C_ADDR_MCP23017  0x20
#define BASE_I2C_ADDR_ADS1115   0x48
#define BASE_I2C_ADDR_PCF8574   0x38
#define BASE_I2C_ADDR_BME280    0x76
#define BASE_I2C_ADDR_SHT31     0x44
```

---

## Uso

El proyecto derivado **DEBE** proporcionar su propio `HwProfile.hpp` sobrescribiendo estos valores según su PCB.

```cpp
// En el proyecto derivado - include/hw/HwProfile.hpp
#define BASE_BOARD_ID           "mi-pcb-v1"
#define BASE_BOARD_NAME         "Mi PCB Personalizada v1"
#define BASE_FLASH_MB           16
#define BASE_PSRAM_MB           8
#define BASE_NATIVE_ETH         0
#define BASE_USE_ETHERNET       1
// ... pines específicos de la PCB
```

---

## Chips Soportados (Resumen)

### RTC (Tiempo Real)
| Chip | Bus | Precisión | Temp | Alarma | Nota |
|------|-----|-----------|------|--------|------|
| DS3231 | I²C | ±2ppm | ✓ | ✓ | Estándar, barato |
| DS3234 | SPI | ±2ppm | ✓ | ✓ | Versión SPI del DS3231 |
| PCF2129 | SPI | ±3ppm | ✓ | ✓ | Ultra-bajo consumo |
| DS1305 | SPI | ±5ppm | - | ✓ | Con trickle charger |
| DS1306 | SPI | ±5ppm | - | ✓ | Como DS1305 + SRAM |
| DS1302 | SPI | ±20ppm | - | - | 3-wire, legado |

> **Principio:** Solo 1-2 RTCs por proyecto. Múltiples opciones = flexibilidad de BOM.

### ADC SPI
| Chip | Resolución | Canales | Vref | Velocidad |
|------|------------|---------|------|-----------|
| MCP3008 | 10-bit | 8 | Ext/Int | 200ksps |
| MCP3208 | 12-bit | 8 | Ext/Int | 100ksps |

### Expansores GPIO SPI
| Chip | Pines | Interrupciones | Multi-chip | Uso típico |
|------|-------|----------------|------------|------------|
| MCP23S17 | 16 | INTA/INTB | 8 por CS (dir SPI) | Salidas/entradas digitales |
| 74HC165 | 8/16/24... | No | Cascada ilimitada | Solo entradas digitales |
| 74HC595 | 8/16/24... | No | Cascada ilimitada | Solo salidas digitales |

> **Expansores:** Múltiples permitidos simultáneamente (direcciones/CS distintos).

---

## Referencias

- [Guía Rápida](GUIA.md#7-boards-soportados-platformioini-envs)
- [Pines por Board](PINES-POR-BOARD.md)
- [Arquitectura](ARCHITECTURE.md#13-perfil-de-hardware-hwprofilehpp--board_configh)