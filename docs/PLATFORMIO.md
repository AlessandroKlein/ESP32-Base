# PlatformIO — Referencia de Configuración de Build

> **Archivo real:** `../platformio.ini`

---

## Propósito

Configuración completa de build para múltiples ESP32 boards con feature flags, library dependencies y environments predefinidos.

---

## Estructura Principal

### 1. Common Settings
```ini
[platformio]
default_envs = esp32doit-devkit-v1
src_dir = src
include_dir = include
lib_dir = lib
test_dir = test
boards_dir = boards
data_dir = data

[platform]
platform = espressif32
platform_version = ~6.6.0
framework = arduino
board_build.core = esp32
```

### 2. Build Flags Comunes
```ini
[common_build_flags]
build_flags =
    ; Version injection
    -D BASE_FW_VERSION="0.13.0"
    -D BASE_HW_VERSION="rev0"
    -D BASE_CONFIG_SCHEMA_VERSION=1
    -D BASE_PROTOCOL_VERSION=1
    
    ; Core features (enabled by default)
    -D BASE_USE_WEB=1
    -D BASE_USE_WIFI=1
    -D BASE_USE_ETHERNET=1
    -D BASE_USE_MQTT=1
    -D BASE_USE_OTA_SIGNED=1
    -D BASE_USE_RBAC=1
    
    ; Industrial buses (disabled by default)
    -D BASE_USE_MODBUS=0
    -D BASE_USE_CAN=0
    -D BASE_USE_BACNET=0
    -D BASE_USE_ZIGBEE=0
    -D BASE_USE_LORA=0
    
    ; Sensors (disabled by default)
    -D BASE_USE_SENSOR_BME280=0
    -D BASE_USE_SENSOR_DS18B20=0
    ...
```

### 3. Library Dependencies
```ini
[common_lib_deps]
lib_deps =
    ; Core
    bblanchon/ArduinoJson@^6.21.5
    links2004/WebSockets@^2.4.1
    knolleary/PubSubClient@^2.8
    ; Industrial
    4-20ma/ModbusMaster@^2.0.1
    jgromes/RadioLib@^6.0.0
    ; I2C expanders
    adafruit/Adafruit MCP23017 Arduino Library@^2.3.0
    adafruit/Adafruit PWM Servo Driver Library@^3.0.0
    adafruit/Adafruit PCF8574@^1.0.0
    ; UART/SPI expanders
    td-er/SC16IS752@^1.0.2
    maxgerhardt/SC18IS602B-arduino@^1.0.0
    ; I2C multiplexer / ADC
    robtillaart/TCA9548@^0.3.2
    robtillaart/ADS1X15@^0.6.2
```

---

## Environments (Boards)

| Env | Board | Flash | PSRAM | Ethernet | Uso |
|-----|-------|-------|-------|----------|-----|
| `esp32doit-devkit-v1` | DOIT DevKit V1 | 4MB | No | LAN8720A/W5500 | **Default** |
| `esp32dev` | ESP32 Genérico | 4MB | No | LAN8720A/W5500 | PCBs custom |
| `esp32-wrover-kit` | ESP32-WROVER-KIT | 4MB | 4MB | LAN8720A | Con PSRAM |
| `esp32-s3-devkitc-1` | ESP32-S3 DevKitC-1 | 8MB | 2MB | W5500 | USB OTG |
| `esp32-s3-box` | ESP32-S3-Box | 16MB | 8MB | W5500 | HMI |
| `esp32-c3-devkitm-1` | ESP32-C3 DevKitM-1 | 4MB | No | W5500 | Low power |
| `esp32-c3-supermini` | ESP32-C3 SuperMini | 4MB | No | W5500 | Ultra compacto |
| `esp32-c6-devkitc-1` | ESP32-C6 DevKitC-1 | 4MB | No | W5500 | WiFi 6, Thread |
| `esp32-h2-devkitm-1` | ESP32-H2 DevKitM-1 | 4MB | No | W5500 | Thread/Zigbee |
| `esp32-p4-function-ev-board` | ESP32-P4 EV Board | 8MB | No | Dual MAC | Alto rendimiento |

---

## Environments de Ejemplo (Proyectos Derivados)

```ini
; Estación Meteorológica
[env:weather-station]
extends = env:esp32doit-devkit-v1
build_flags =
    ${env:esp32doit-devkit-v1.build_flags}
    -D BASE_USE_SENSOR_BME280=1
    -D BASE_USE_SENSOR_DS18B20=1
    -D BASE_USE_MQTT=1

; Gateway Industrial
[env:industrial-gateway]
extends = env:esp32doit-devkit-v1
build_flags =
    ${env:esp32doit-devkit-v1.build_flags}
    -D BASE_USE_ETHERNET=1
    -D BASE_USE_MODBUS=1
    -D BASE_USE_CAN=1
    -D BASE_USE_MQTT=1
    -D BASE_USE_ADS1115=1

; Sensor LoRaWAN
[env:lora-sensor]
extends = env:esp32-c3-devkitm-1
build_flags =
    ${env:esp32-c3-devkitm-1.build_flags}
    -D BASE_USE_LORA=1
    -D BASE_USE_DEEP_SLEEP=1
    -D BASE_USE_WEB=0
    -D BASE_USE_WIFI=0
```

---

## Comandos Útiles

```bash
# Compilar board por defecto
pio run

# Compilar board específica
pio run -e esp32doit-devkit-v1
pio run -e esp32-s3-devkitc-1

# Compilar todos los envs
pio run

# Subir a dispositivo
pio run -e esp32doit-devkit-v1 -t upload

# Monitor serial
pio device monitor -e esp32doit-devkit-v1

# Limpiar build
pio run -t clean

# Ver config
pio project config
```

---

## Referencias

- [Guía Rápida](GUIA.md#2-clonar-y-compilar-hello-world)
- [Boards Soportados](GUIA.md#7-boards-soportados-platformioini-envs)
- [Pines por Board](PINES-POR-BOARD.md)
- [Arquitectura](ARCHITECTURE.md#14-versionado-y-release)