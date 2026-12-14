# PINES POR BOARD — Mapeo GPIO por Entorno PlatformIO

> **Versión:** 1.0 | **Fecha:** 2026-12-13 | **Basado en:** `include/hw/HwProfile.hpp` + `platformio.ini` envs
> **Nota:** Pines marcados con `*` son fijos por hardware (no configurables). Pines con `~` son defaults en `config_master.h` (configurables si `BASE_PINS_FROM_FILE=0`).

---

## 1. ESP32 Clásico (Dual Core, Xtensa, 4MB Flash)

### 1.1 esp32doit-devkit-v1 (DEFAULT) — DOIT DevKit V1

| Función | GPIO | Nota |
|---------|------|------|
| **I2C Principal** | | |
| SDA | 21 ~ | |
| SCL | 22 ~ | |
| **I2C Secundario** | | |
| SDA_ALT | 0 ~ | No usado por defecto |
| SCL_ALT | 0 ~ | No usado por defecto |
| **OneWire** | | |
| DS18B20 | 27 ~ | |
| **ADC (Solo ADC1: GPIO 32-39)** | | |
| Batería | 34 ~ | ADC1_CH6, solo lectura |
| Solar | 35 ~ | ADC1_CH7, solo lectura |
| CO | 36 ~ | ADC1_CH0, solo lectura (VP) |
| Veleta | 39 ~ | ADC1_CH3, solo lectura (VN) |
| **PCNT** | | |
| Lluvia | 25 ~ | |
| Viento | 26 ~ | |
| **UART0 (USB/Serial)** | | |
| TX | 1 * | USB CDC |
| RX | 3 * | USB CDC |
| **UART1 (Libre)** | | |
| TX | 15 ~ | |
| RX | 2 ~ | |
| **UART2 (Libre)** | | |
| TX | 17 ~ | |
| RX | 16 ~ | |
| **SPI (VSPI - Hardware)** | | |
| SCK | 18 * | |
| MISO | 19 * | |
| MOSI | 23 * | |
| CS | 5 ~ | Compartido |
| **Chip Selects** | | |
| W5500 | 5 ~ | Comparte SPI CS |
| SD | 4 ~ | |
| LoRa | 10 ~ | |
| MCP23017 | 15 ~ | |
| ADS1115 | 0 ~ | I2C, no usa CS |
| **Ethernet W5500 (SPI dedicado)** | | |
| SCK | 18 * | Comparte VSPI SCK |
| MISO | 19 * | Comparte VSPI MISO |
| MOSI | 23 * | Comparte VSPI MOSI |
| CS | 5 ~ | |
| RST | 14 ~ | |
| IRQ | 23 ~ | Comparte MOSI (cuidado) |
| **Ethernet LAN8720A (RMII - Pines FIJOS)** | | |
| MDC | 23 * | EMAC fijo |
| MDIO | 18 * | EMAC fijo |
| PHY_ADDR | 1 * | Hardware |
| POWER | -1 * | No usado |
| TXD0 | 19 * | EMAC fijo |
| TXD1 | 22 * | EMAC fijo |
| TX_EN | 21 * | EMAC fijo |
| RXD0 | 25 * | EMAC fijo |
| RXD1 | 26 * | EMAC fijo |
| CRS_DV | 27 * | EMAC fijo |
| RX_ER | 13 * | EMAC fijo |
| REF_CLK | 0 * | EMAC fijo (GPIO0 strapping!) |
| **CAN (TWAI)** | | |
| TX | 5 ~ | |
| RX | 4 ~ | |
| **Modbus RS485** | | |
| RX | 16 ~ | UART2 RX |
| TX | 17 ~ | UART2 TX |
| DE/RE | 0 ~ | No usado por defecto |
| **LoRa (SX126x/SX127x)** | | |
| CS | 10 ~ | SPI |
| RST | 32 ~ | |
| DIO1 | 26 ~ | Comparte PCNT_WIND |
| BUSY | 27 ~ | Comparte OneWire |
| **Zigbee/Thread (UART)** | | |
| RX | 18 ~ | Comparte VSPI SCK |
| TX | 19 ~ | Comparte VSPI MISO |

> ⚠️ **Conflictos conocidos en DOIT DevKit V1:**
> - GPIO0: EMAC REF_CLK (LAN8720A) + Strapping BOOT — **No usar** si Ethernet nativo
> - GPIO5: W5500 CS + CAN TX — **Elegir uno**
> - GPIO18/19/23: SPI compartido (VSPI + W5500 + Zigbee) — **Solo un maestro SPI a la vez**
> - GPIO21/22: I2C + EMAC TX_EN/TXD1 — **No usar I2C si LAN8720A activo**
> - GPIO25/26/27: PCNT + EMAC RXD0/1/CRS_DV — **No usar PCNT si LAN8720A activo**

### 1.2 esp32dev — ESP32 Dev Module (Genérico)

| Función | GPIO | Nota |
|---------|------|------|
| Igual que DOIT DevKit V1 | | Mismo pinout estándar ESP32-WROOM-32 |

### 1.3 esp32-wrover-kit — ESP32-WROVER-KIT (4MB PSRAM)

| Función | GPIO | Nota |
|---------|------|------|
| **I2C Principal** | 21, 22 | |
| **I2C Secundario** | 0, 0 | |
| **OneWire** | 27 | |
| **ADC** | 34, 35, 36, 39 | |
| **PCNT** | 25, 26 | |
| **UART1** | 15, 2 | |
| **UART2** | 17, 16 | |
| **SPI (VSPI)** | 18, 19, 23, 5 | |
| **Chip Selects** | 5, 4, 10, 15, 0 | W5500, SD, LoRa, MCP23017, ADS1115 |
| **W5500** | 18, 19, 23, 5, 14, 23 | |
| **LAN8720A (RMII)** | 23, 18, 1, -1, 19, 22, 21, 25, 26, 27, 13, 0 | Pines fijos EMAC |
| **CAN** | 5, 4 | |
| **Modbus** | 16, 17, 0 | |
| **LoRa** | 10, 32, 26, 27 | |
| **Zigbee** | 18, 19 | |
| **PSRAM** | - | Integrada (GPIO 16/17 compartidos con flash) |

> ⚠️ **Nota PSRAM:** GPIO 16/17 usados por PSRAM octal — **No usar** para UART2/Modbus si PSRAM habilitado. Usar UART1 (GPIO 15/2) o remapear.

---

## 2. ESP32-S3 (Dual Core, Xtensa, USB OTG, 8-16MB Flash, 2-8MB PSRAM)

### 2.1 esp32-s3-devkitc-1 — ESP32-S3 DevKitC-1 (8MB Flash, 2MB PSRAM)

| Función | GPIO | Nota |
|---------|------|------|
| **I2C Principal** | 8, 9 ~ | SDA, SCL (defaults S3) |
| **I2C Secundario** | 0, 0 ~ | |
| **OneWire** | 27 ~ | |
| **ADC (ADC1: 1-10, ADC2: 11-20)** | | |
| Batería | 1 ~ | ADC1_CH0 |
| Solar | 2 ~ | ADC1_CH1 |
| CO | 3 ~ | ADC1_CH2 |
| Veleta | 4 ~ | ADC1_CH3 |
| **PCNT** | 5, 6 ~ | |
| **UART0 (USB/Serial)** | 43, 44 * | USB CDC (pines internos) |
| **UART1 (Libre)** | 17, 18 ~ | TX, RX |
| **UART2 (Libre)** | 19, 20 ~ | TX, RX |
| **SPI (FSPI - Hardware)** | | |
| SCK | 12 * | |
| MISO | 13 * | |
| MOSI | 11 * | |
| CS | 10 ~ | |
| **Chip Selects** | | |
| W5500 | 10 ~ | SPI CS |
| SD | 39 ~ | |
| LoRa | 40 ~ | |
| MCP23017 | 41 ~ | |
| ADS1115 | 0 ~ | I2C |
| **Ethernet W5500 (SPI dedicado)** | | |
| SCK | 12 * | FSPI SCK |
| MISO | 13 * | FSPI MISO |
| MOSI | 11 * | FSPI MOSI |
| CS | 10 ~ | |
| RST | 14 ~ | |
| IRQ | 15 ~ | |
| **Ethernet LAN8720A** | ❌ NO SOPORTADO | S3 no tiene EMAC nativo |
| **CAN (TWAI)** | 5, 6 ~ | |
| **Modbus RS485** | 19, 20 ~ | UART2 |
| **LoRa** | 40, 41, 42, 45 ~ | CS, RST, DIO1, BUSY |
| **Zigbee/Thread** | 17, 18 ~ | UART1 |
| **USB OTG** | 19, 20 * | D-, D+ (pines fijos) |
| **PSRAM** | - | Octal SPI (pines internos) |

### 2.2 esp32-s3-box — ESP32-S3-Box (16MB Flash, 8MB PSRAM)

| Función | GPIO | Nota |
|---------|------|------|
| **I2C Principal** | 8, 9 | Pantalla + touch |
| **I2C Secundario** | 3, 4 | Expansión |
| **OneWire** | 27 | |
| **ADC** | 1, 2, 3, 4 | |
| **PCNT** | 5, 6 | |
| **UART0** | 43, 44 | USB CDC |
| **UART1** | 17, 18 | |
| **UART2** | 19, 20 | |
| **SPI (FSPI)** | 12, 13, 11, 10 | Pantalla SPI |
| **SPI (HSPI)** | 35, 36, 37, 38 | SD Card / Expansión |
| **Chip Selects** | 10, 39, 40, 41, 0 | Pantalla, SD, LoRa, MCP23017, ADS1115 |
| **W5500** | 35, 36, 37, 38, 14, 15 | En HSPI |
| **LAN8720A** | ❌ NO SOPORTADO | |
| **CAN** | 5, 6 | |
| **Modbus** | 19, 20 | |
| **LoRa** | 40, 41, 42, 45 | |
| **Zigbee** | 17, 18 | |
| **Display** | 35-38 | SPI dedicado |
| **Touch** | 8, 9 | I2C |
| **Mic/Codec** | 46, 47, 48 | I2S |

---

## 3. ESP32-C3 (Single Core, RISC-V, 4MB Flash)

### 3.1 esp32-c3-devkitm-1 — ESP32-C3 DevKitM-1

| Función | GPIO | Nota |
|---------|------|------|
| **I2C Principal** | 8, 9 ~ | SDA, SCL (defaults C3) |
| **I2C Secundario** | 0, 0 ~ | |
| **OneWire** | 10 ~ | |
| **ADC (ADC1: 0-5)** | | |
| Batería | 2 ~ | ADC1_CH2 |
| Solar | 3 ~ | ADC1_CH3 |
| CO | 4 ~ | ADC1_CH4 |
| Veleta | 5 ~ | ADC1_CH5 |
| **PCNT** | 6, 7 ~ | |
| **UART0 (USB/Serial)** | 20, 19 * | USB CDC |
| **UART1 (Libre)** | 6, 7 ~ | TX, RX (comparten PCNT) |
| **SPI (FSPI)** | | |
| SCK | 4 * | |
| MISO | 3 * | |
| MOSI | 2 * | |
| CS | 1 ~ | |
| **Chip Selects** | | |
| W5500 | 1 ~ | SPI CS |
| SD | 10 ~ | |
| LoRa | 18 ~ | |
| MCP23017 | 19 ~ | |
| ADS1115 | 0 ~ | I2C |
| **Ethernet W5500 (SPI)** | | |
| SCK | 4 * | FSPI SCK |
| MISO | 3 * | FSPI MISO |
| MOSI | 2 * | FSPI MOSI |
| CS | 1 ~ | |
| RST | 5 ~ | |
| IRQ | 6 ~ | |
| **LAN8720A** | ❌ NO SOPORTADO | C3 no tiene EMAC |
| **CAN (TWAI)** | ❌ NO SOPORTADO | C3 no tiene TWAI |
| **Modbus RS485** | 6, 7 ~ | UART1 (comparten PCNT) |
| **LoRa** | 18, 19, 20, 21 ~ | CS, RST, DIO1, BUSY |
| **Zigbee/Thread** | 6, 7 ~ | UART1 |
| **Deep Sleep** | ✅ SOPORTADO | RTC GPIO: 0-5 |
| **Strapping** | | GPIO2, GPIO8, GPIO9 — cuidado al boot |

### 3.2 esp32-c3-supermini — ESP32-C3 SuperMini (Ultra compacto)

| Función | GPIO | Nota |
|---------|------|------|
| **Pines disponibles:** | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 18, 19, 20, 21 | 15 GPIOs expuestos |
| **I2C Principal** | 8, 9 | |
| **OneWire** | 10 | |
| **ADC** | 2, 3, 4, 5 | |
| **PCNT** | 6, 7 | |
| **UART0** | 20, 19 | USB CDC |
| **UART1** | 6, 7 | Comparten PCNT |
| **SPI** | 4, 3, 2, 1 | SCK, MISO, MOSI, CS |
| **W5500** | 4, 3, 2, 1, 5, 6 | En SPI principal |
| **LoRa** | 18, 19, 20, 21 | |
| **Deep Sleep** | ✅ | RTC GPIO 0-5 |

---

## 4. ESP32-C6 (Single Core, RISC-V, WiFi 6, Thread/Zigbee, 4MB Flash)

### 4.1 esp32-c6-devkitc-1 — ESP32-C6 DevKitC-1

| Función | GPIO | Nota |
|---------|------|------|
| **I2C Principal** | 8, 9 ~ | SDA, SCL |
| **I2C Secundario** | 0, 0 ~ | |
| **OneWire** | 10 ~ | |
| **ADC (ADC1: 0-5)** | | |
| Batería | 2 ~ | |
| Solar | 3 ~ | |
| CO | 4 ~ | |
| Veleta | 5 ~ | |
| **PCNT** | 6, 7 ~ | |
| **UART0 (USB/Serial)** | 20, 19 * | USB CDC |
| **UART1 (Libre)** | 6, 7 ~ | Comparten PCNT |
| **SPI (FSPI)** | 4, 3, 2, 1 * | SCK, MISO, MOSI, CS |
| **Chip Selects** | 1, 10, 18, 19, 0 | W5500, SD, LoRa, MCP23017, ADS1115 |
| **W5500** | 4, 3, 2, 1, 5, 6 | |
| **LAN8720A** | ❌ NO SOPORTADO | |
| **CAN** | ❌ NO SOPORTADO | No TWAI |
| **Modbus** | 6, 7 ~ | UART1 |
| **LoRa** | 18, 19, 20, 21 ~ | |
| **Zigbee/Thread** | ✅ SOPORTADO | Radio 802.15.4 integrada |
| **Matter** | ✅ SOPORTADO | Thread + BLE |
| **Deep Sleep** | ✅ | RTC GPIO 0-5 |
| **BLE 5.3** | ✅ | Integrado |

---

## 5. ESP32-H2 (Single Core, RISC-V, Thread/Zigbee, 4MB Flash, Sin WiFi)

### 5.1 esp32-h2-devkitm-1 — ESP32-H2 DevKitM-1

| Función | GPIO | Nota |
|---------|------|------|
| **I2C Principal** | 8, 9 ~ | SDA, SCL |
| **I2C Secundario** | 0, 0 ~ | |
| **OneWire** | 10 ~ | |
| **ADC (ADC1: 0-5)** | | |
| Batería | 2 ~ | |
| Solar | 3 ~ | |
| CO | 4 ~ | |
| Veleta | 5 ~ | |
| **PCNT** | 6, 7 ~ | |
| **UART0 (USB/Serial)** | 20, 19 * | USB CDC |
| **UART1 (Libre)** | 6, 7 ~ | Comparten PCNT |
| **SPI (FSPI)** | 4, 3, 2, 1 * | SCK, MISO, MOSI, CS |
| **Chip Selects** | 1, 10, 18, 19, 0 | W5500, SD, LoRa, MCP23017, ADS1115 |
| **W5500** | 4, 3, 2, 1, 5, 6 | |
| **LAN8720A** | ❌ NO SOPORTADO | |
| **CAN** | ❌ NO SOPORTADO | |
| **Modbus** | 6, 7 ~ | UART1 |
| **LoRa** | 18, 19, 20, 21 ~ | |
| **Zigbee/Thread** | ✅ SOPORTADO | Radio 802.15.4 integrada (SoC principal) |
| **Matter** | ✅ | Sobre Thread |
| **Deep Sleep** | ✅ | RTC GPIO 0-5 |
| **WiFi** | ❌ NO TIENE | Solo 802.15.4 + BLE |
| **BLE 5.3** | ✅ | Integrado |

---

## 6. ESP32-P4 (Dual Core, High Perf, Ethernet MAC, 8-16MB Flash)

### 6.1 esp32-p4-function-ev-board — ESP32-P4 Function EV Board

| Función | GPIO | Nota |
|---------|------|------|
| **I2C Principal** | 8, 9 ~ | SDA, SCL |
| **I2C Secundario** | 0, 0 ~ | |
| **OneWire** | 27 ~ | |
| **ADC (SAR ADC: 0-9)** | | |
| Batería | 1 ~ | |
| Solar | 2 ~ | |
| CO | 3 ~ | |
| Veleta | 4 ~ | |
| **PCNT** | 5, 6 ~ | |
| **UART0 (USB/Serial)** | 43, 44 * | USB CDC |
| **UART1 (Libre)** | 17, 18 ~ | |
| **UART2 (Libre)** | 19, 20 ~ | |
| **SPI (FSPI)** | 12, 13, 11, 10 * | SCK, MISO, MOSI, CS |
| **Chip Selects** | 10, 39, 40, 41, 0 | W5500, SD, LoRa, MCP23017, ADS1115 |
| **W5500** | 12, 13, 11, 10, 14, 15 | En FSPI |
| **Ethernet MAC 0 (RMII)** | ✅ SOPORTADO | Pines dedicados (ver datasheet) |
| **Ethernet MAC 1 (RMII)** | ✅ SOPORTADO | Segundo puerto ETH nativo |
| **LAN8720A** | ✅ SOPORTADO | En MAC 0 o 1 |
| **CAN (TWAI)** | ✅ SOPORTADO | 2 controladores TWAI |
| **Modbus** | 19, 20 ~ | UART2 |
| **LoRa** | 40, 41, 42, 45 ~ | |
| **Zigbee/Thread** | ❌ NO SOPORTADO | No radio 802.15.4 |
| **PSRAM** | ✅ | Octal SPI opcional |
| **USB 2.0 OTG** | ✅ | High Speed |
| **MIPI CSI/DSI** | ✅ | Cámara/Display |

---

## 7. Resumen de Capacidad por Familia

| Feature | ESP32 Clásico | ESP32-S3 | ESP32-C3 | ESP32-C6 | ESP32-H2 | ESP32-P4 |
|---------|---------------|----------|----------|----------|----------|----------|
| **Núcleos** | 2 (Xtensa) | 2 (Xtensa) | 1 (RISC-V) | 1 (RISC-V) | 1 (RISC-V) | 2 (RISC-V) |
| **Flash** | 4-16MB | 8-32MB | 4-16MB | 4-16MB | 4-16MB | 8-32MB |
| **PSRAM** | Opcional (WROVER) | Sí (octal) | No | No | No | Opcional |
| **WiFi** | 4 (b/g/n) | 4/5/6 (b/g/n/ax) | 4 (b/g/n) | 6 (b/g/n/ax) | ❌ | 6/7 (b/g/n/ax/be) |
| **BLE** | 4.2 | 5.0 | 5.0 | 5.3 | 5.3 | 5.3 |
| **Thread/Zigbee** | ❌ | ❌ | ❌ | ✅ (802.15.4) | ✅ (802.15.4) | ❌ |
| **Matter** | ❌ | ❌ | ❌ | ✅ | ✅ | ❌ |
| **Ethernet MAC** | 1 (EMAC) | ❌ | ❌ | ❌ | ❌ | 2 (MAC) |
| **LAN8720A (RMII)** | ✅ | ❌ | ❌ | ❌ | ❌ | ✅ x2 |
| **W5500 (SPI)** | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| **CAN (TWAI)** | ✅ | ✅ | ❌ | ❌ | ❌ | ✅ x2 |
| **USB OTG** | ❌ | ✅ (FS) | ❌ | ❌ | ❌ | ✅ (HS) |
| **USB CDC** | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| **ADC1** | 8 ch (32-39) | 10 ch | 6 ch | 6 ch | 6 ch | 10 ch |
| **ADC2** | 10 ch (0-15*) | 10 ch | ❌ | ❌ | ❌ | 10 ch |
| **DAC** | 2 ch (25,26) | 2 ch | ❌ | ❌ | ❌ | 2 ch |
| **Touch** | 10 ch | 14 ch | ❌ | ❌ | ❌ | 14 ch |
| **I2S** | 2 | 2 | 1 | 1 | 1 | 2 |
| **Deep Sleep** | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| **UART** | 3 | 3 | 2 | 2 | 2 | 3 |
| **SPI** | 4 (VSPI/HSPI) | 3 (FSPI/HSPI) | 1 (FSPI) | 1 (FSPI) | 1 (FSPI) | 4 |
| **PCNT** | 8 | 4 | 2 | 2 | 2 | 8 |
| **PWM (LEDC)** | 16 ch | 8 ch | 6 ch | 6 ch | 6 ch | 8 ch |
| **GPIO Total** | 34 | 45 | 22 | 22 | 22 | 52 |

---

## 8. Configuración en platformio.ini

### 8.1 Seleccionar Board
```ini
; En platformio.ini de TU proyecto
[env:mi-board]
board = esp32doit-devkit-v1  ; Cambiar según tu hardware
```

### 8.2 Sobrescribir Pines (build_flags)
```ini
build_flags =
    ; Pines custom para tu PCB
    -D PIN_I2C_SDA=18
    -D PIN_I2C_SCL=19
    -D PIN_ONEWIRE=21
    -D PIN_CS_W5500=22
    -D PIN_CS_SD=23
    ; Identity
    -D BASE_BOARD_ID="mi-pcb-v1"
    -D BASE_HW_VERSION="rev2"
    -D BASE_FLASH_MB=16
```

### 8.3 Forzar Ethernet PHY
```ini
build_flags =
    ; Forzar W5500 aunque sea ESP32 clásico
    -D BASE_ETH_PHY_W5500=1
    -D BASE_ETH_PHY_NATIVE=0
    ; O forzar LAN8720A (solo clásico)
    -D BASE_ETH_PHY_LAN8720A=1
    -D BASE_NATIVE_ETH=1
```

### 8.4 Habilitar Features por Board
```ini
[env:weather-station]
extends = env:esp32doit-devkit-v1
build_flags =
    ${env:esp32doit-devkit-v1.build_flags}
    -D BASE_USE_SENSOR_BME280=1
    -D BASE_USE_SENSOR_DS18B20=1
    -D BASE_USE_MQTT=1

[env:industrial-gateway]
extends = env:esp32doit-devkit-v1
build_flags =
    ${env:esp32doit-devkit-v1.build_flags}
    -D BASE_USE_ETHERNET=1
    -D BASE_USE_MODBUS=1
    -D BASE_USE_CAN=1
    -D BASE_USE_ADS1115=1

[env:lora-sensor]
extends = env:esp32-c3-devkitm-1
build_flags =
    ${env:esp32-c3-devkitm-1.build_flags}
    -D BASE_USE_LORA=1
    -D BASE_USE_DEEP_SLEEP=1
    -D BASE_USE_WEB=0
```

---

## 9. Validación de Pines

```bash
# Siempre validar ANTES de compilar
python scripts/validate_config_master.py include/config_master.h

# Salida esperada:
# OK: 42 pines, 28 dir I2C validados sin conflictos
```

### 9.1 Errores Comunes por Board

| Board | Error Típico | Solución |
|-------|--------------|----------|
| ESP32 Clásico + LAN8720A | I2C (21,22) colisiona con EMAC | Deshabilitar I2C principal o usar I2C secundario |
| ESP32 Clásico | GPIO0 usado (REF_CLK) | No usar GPIO0 para nada si LAN8720A activo |
| ESP32-S3 | UART2 en GPIO 16/17 | Usar UART1 (17,18) — 16/17 = PSRAM |
| ESP32-C3/C6/H2 | CAN no disponible | Usar Modbus RS485 o SPI-CAN (MCP2515) |
| ESP32-C3 SuperMini | Pocos GPIOs | Planificar pines cuidadosamente; usar expansores I2C |
| ESP32-P4 | ETH MAC pines fijos | Consultar datasheet para MAC0/MAC1 pinout |

---

## 10. Referencias

- `include/hw/HwProfile.hpp` — Pines por defecto por board
- `include/config_master.h` — Tu configuración (validada compile-time)
- `platformio.ini` — Envs definidos con `board_build.mcu`
- `docs/ARCHITECTURE.md` — Sección 13: Perfil de Hardware
- Espressif Datasheets: ESP32, ESP32-S3, ESP32-C3, ESP32-C6, ESP32-H2, ESP32-P4

---

**FIN — Consultar este documento al diseñar PCB o portar a nueva board.**