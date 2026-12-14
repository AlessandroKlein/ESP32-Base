# Config Master — Referencia de Configuración Maestra

> **Archivo real:** `../include/config_master.h` (generado desde `config_master.h.template`)

---

## Propósito

Punto único de configuración de hardware para el firmware. Centraliza:
- Pines GPIO (I2C, SPI, UART, ADC, PCNT, OneWire)
- Direcciones I2C de expansores y sensores
- Feature flags (`USE_*`) para activar/desactivar funcionalidades
- Validaciones en tiempo de compilación (`#error` si hay colisiones)

---

## Estructura

### 1. Identificación del Proyecto
```cpp
#define PROJECT_NAME        "MiProyecto"
#define PROJECT_VERSION     "1.0.0"
#define PROJECT_BOARD       "esp32doit-devkit-v1"
```

### 2. Pines GPIO
```cpp
// I2C principal
#define PIN_I2C_SDA           21
#define PIN_I2C_SCL           22

// OneWire
#define PIN_ONEWIRE           27

// ADC (solo ADC1 en ESP32 clásico)
#define PIN_ADC_BATTERY       34
#define PIN_ADC_SOLAR         35

// UART
#define PIN_UART_TX           15
#define PIN_UART_RX           2

// SPI (VSPI)
#define PIN_SPI_SCK           18
#define PIN_SPI_MISO          19
#define PIN_SPI_MOSI          23
#define PIN_SPI_CS            5

// Chip-Select individuales
#define PIN_CS_W5500          5
#define PIN_CS_SD             4
```

### 3. Direcciones I2C
```cpp
#define I2C_ADDR_MCP23017     0x20
#define I2C_ADDR_ADS1115      0x48
#define I2C_ADDR_PCF8574      0x38
#define I2C_ADDR_BME280       0x76
#define I2C_ADDR_SHT31        0x44
```

### 4. Feature Flags
```cpp
// Red
#define USE_ETHERNET   1
#define USE_WIFI       1
#define USE_MQTT       1

// Sensores
#define USE_SENSOR_BME280   1
#define USE_SENSOR_DS18B20  1
```

### 5. Validaciones Compile-Time
```cpp
// Ejemplo: error si dos pines no-nulos son iguales
#if PIN_I2C_SDA == PIN_I2C_SCL
#error "PIN_I2C_SDA y PIN_I2C_SCL no pueden ser el mismo pin"
#endif
```

---

## Uso

1. **Copiar template:**
   ```bash
   cp include/config_master.h.template include/config_master.h
   ```

2. **Editar pines y flags** según tu hardware

3. **Validar:**
   ```bash
   python scripts/validate_config_master.py include/config_master.h
   ```

4. **Compilar:**
   ```bash
   pio run -e esp32doit-devkit-v1
   ```

---

## Referencias

- [Guía Rápida](GUIA.md#5-configurar-hardware-config_masterh)
- [Pines por Board](PINES-POR-BOARD.md)
- [Arquitectura](ARCHITECTURE.md#4-configuración-configmanager)