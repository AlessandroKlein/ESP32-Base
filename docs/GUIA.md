# GUÍA DE INICIO RÁPIDO — ESP32-Base

> **Versión:** 1.0 | **Fecha:** 2026-12-13 | **Target:** v0.13.0+
> **Tiempo estimado:** 15 min (hello world) → 1 hora (proyecto completo)

---

## 1. Prerrequisitos

| Herramienta | Versión Mínima | Instalación |
|-------------|----------------|-------------|
| **PlatformIO CLI** | 6.1+ | `pip install platformio` o `brew install platformio` |
| **Python** | 3.10+ | python.org / `winget install Python.Python.3.11` |
| **Git** | 2.30+ | git-scm.com |
| **mkdocs + material** | 1.5+ / 9.0+ | `pip install mkdocs mkdocs-material` |
| **VS Code + PlatformIO IDE** | Opcional | Extensión "PlatformIO IDE" |

**Verificar:**
```bash
pio --version
python --version
mkdocs --version
```

---

## 2. Clonar y Compilar (Hello World)

```bash
# 1. Clonar
git clone https://github.com/AlessandroKlein/ESP32-Base.git
cd ESP32-Base

# 2. Configurar secrets (OBLIGATORIO antes de compilar)
cp include/secrets.h.example include/secrets.h
# Editar include/secrets.h con tus credenciales WiFi

# 3. Compilar board por defecto (ESP32 DevKit V1 DOIT)
pio run -e esp32doit-devkit-v1

# 4. Subir a dispositivo (conectado por USB)
pio run -e esp32doit-devkit-v1 -t upload

# 5. Monitor serial
pio device monitor -e esp32doit-devkit-v1
```

**Salida esperada:**
```
[SemaCore] Starting v0.13.0 on esp32doit-devkit-v1 (rev0)
[WiFiManager] Connecting to "TU_SSID"...
[WiFiManager] Connected: 192.168.1.XXX
[HttpServer] Dashboard: http://192.168.1.XXX/
[HttpServer] API: http://192.168.1.XXX/api/v1/
[SemaCore] Ready
```

---

## 3. Acceder al Dashboard

| Interfaz | URL | Descripción |
|----------|-----|-------------|
| **Dashboard Web** | `http://<IP>/` | UI dark/light, sensores live, diagnósticos |
| **REST API** | `http://<IP>/api/v1/` | JSON status, config, sensors, history, OTA |
| **WebSocket** | `ws://<IP>/ws` | Medidas live, eventos, estado en tiempo real |
| **OTA Check** | `POST /api/v1/ota/check` | Verificar releases GitHub |

**Credenciales por defecto:**
- API Key: `BASE_API_KEY` de `secrets.h`
- Header: `X-API-Key: <tu_api_key>`

---

## 4. Estructura del Proyecto

```
ESP32-Base/
├── include/                    # Headers públicos (API)
│   ├── core/                   # Core: Version, SemaCore, Module, Config, EventBus, Scheduler
│   ├── hw/                     # Hardware: HwProfile.hpp (board identity, pins, features)
│   ├── base/                   # Base: board_config.h, core_hooks.h, chip.hpp
│   ├── network/                # WiFi, Ethernet, MQTT
│   ├── web/                    # HttpServer, Auth, OTA
│   ├── storage/                # NvsStore, HistoryStore, Storage
│   ├── sensors/                # SensorManager, Sensor, SensorFactory
│   ├── publishers/             # PublisherManager, HttpPublisher, MqttPublisher
│   ├── alarms/                 # RuleEngine, EventLog
│   ├── modules/                # ModuleRegistry, IModule
│   ├── prediction/             # IForecast
│   └── config_master.h         # CONFIGURACIÓN MAESTRA (pines, I2C, flags) ← EDITAR ESTE
├── src/                        # Implementaciones (.cpp)
│   └── (mirror de include/)
├── docs/                       # Documentación (mkdocs)
│   ├── DESIGN_SYSTEM.md        # Sistema visual
│   ├── ARCHITECTURE.md         # Arquitectura técnica
│   ├── UI_GUIDELINES.md        # Guías UI/UX
│   ├── REGLAS-DE-TRABAJO.md    # Flujo desarrollo
│   ├── VERSIONADO.md           # SemVer, commits, releases
│   ├── CHANGELOG.md            # Historial versiones
│   ├── MEJORAS.md              # Roadmap 9 fases
│   ├── CONTINUACION.md         # Estado actual
│   ├── PENDIENTES.md           # Backlog
│   ├── DUDAS-Y-DECISIONES.md   # ADRs
│   ├── GUIA.md                 # Este archivo
│   └── PINES-POR-BOARD.md      # Mapeo pines por env
├── scripts/                    # Utilidades
│   ├── validate_config_master.py  # Validación pines/I2C compile-time
│   └── pre_build.py / post_build.py
├── platformio.ini              # Build config: envs, flags, deps
├── firmware_manifest.json      # OTA manifest template
├── include/secrets.h           # SECRETOS REALES (NO SUBIR - .gitignore)
├── include/secrets.h.example   # Plantilla pública
├── library.json                # PlatformIO registry metadata
└── README.md                   # Overview
```

---

## 5. Configurar Hardware (config_master.h)

**El archivo único de configuración:** `include/config_master.h`

```bash
# Copiar template si no existe
cp include/config_master.h.template include/config_master.h
```

### 5.1 Pines Principales (ejemplos)

```cpp
// I2C principal
#define PIN_I2C_SDA           21
#define PIN_I2C_SCL           22

// OneWire (DS18B20)
#define PIN_ONEWIRE           27

// ADC (solo ADC1 en ESP32 clásico: GPIO 32-39)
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

// Chip Selects (DEBEN SER ÚNICOS - validado en compile-time)
#define PIN_CS_W5500          5
#define PIN_CS_SD             4
#define PIN_CS_LORA           10
```

### 5.2 Feature Flags (activar/desactivar funcionalidades)

```cpp
// Red
#define USE_ETHERNET   1
#define USE_WIFI       1
#define USE_MQTT       1

// Buses industriales
#define USE_MODBUS_RTU 1
#define USE_CAN        1

// Expansores
#define USE_MCP23017   1
#define USE_PCF8574    1
#define USE_ADS1115    1

// Sensores (activar solo los que uses)
#define USE_SENSOR_BME280   1
#define USE_SENSOR_DS18B20  1
#define USE_SENSOR_ADC      1
```

### 5.3 Validación Automática

```bash
# Validar pines e I2C ANTES de compilar
python scripts/validate_config_master.py include/config_master.h
```

**Salida exitosa:**
```
OK: 42 pines, 28 dir I2C validados sin conflictos
```

**Error típico:**
```
ERROR: CONFLICTO PINES: PIN_CS_W5500 (5) == PIN_CS_SD (5)
```

---

## 6. Crear Proyecto Derivado

### 6.1 Opción A: Como librería PlatformIO (Recomendado)

**platformio.ini de TU proyecto:**
```ini
[env:mi-board]
platform = espressif32
board = esp32doit-devkit-v1
framework = arduino

lib_deps =
    https://github.com/AlessandroKlein/ESP32-Base.git#v0.13.0

build_flags =
    ; Activar lo que necesites
    -D BASE_USE_SENSOR_BME280=1
    -D BASE_USE_SENSOR_DS18B20=1
    -D BASE_USE_MODBUS=1
    -D BASE_USE_ETHERNET=1
    ; Tu config_master.h sobrescribe pines
    -D BASE_BOARD_ID="mi-proyecto-v1"
    -D BASE_HW_VERSION="rev1"
```

**main.cpp de TU proyecto:**
```cpp
#include <SemaCore.hpp>
#include "SemaGlue.h"  // Implementa coreHooks() - ver abajo

void setup() {
    Serial.begin(115200);
    SemaCore::instance().setup();
}

void loop() {
    SemaCore::instance().loop();
}
```

**SemaGlue.h (hooks de dominio - LO MÍNIMO QUE NECESITAS):**
```cpp
#pragma once
#include <base/core_hooks.h>

namespace base {
    CoreHooks& coreHooks() {
        static CoreHooks hooks;
        return hooks;
    }
}

// Registrar tus sensores
base::coreHooks().registerDefaultSensors = [](SensorManager& m) {
    m.registerSensor("EXT", "BME280", "I2C", {{"addr", "0x76"}});
    m.registerSensor("INT", "DS18B20", "OneWire", {{"pin", "27"}});
};

// JSON personalizado para /api/v1/sensors
base::coreHooks().sensorsJson = [](const SemaCore& core, bool imperial) {
    // Genera JSON con magnitudes derivadas (heat index, dew point, etc.)
    return "{}";
};
```

### 6.2 Opción B: Fork del Repo (Control Total)

```bash
# 1. Fork en GitHub → clone tu fork
git clone https://github.com/TU_USUARIO/ESP32-Base.git
cd ESP32-Base

# 2. Renombrar proyecto
# Editar library.json: "name": "MiProyecto-Base"

# 3. Configurar tu board en HwProfile.hpp
# Editar include/hw/HwProfile.hpp con tu identidad

# 4. Configurar pines en config_master.h
cp include/config_master.h.template include/config_master.h
# Editar pines, flags, I2C

# 5. Configurar secrets
cp include/secrets.h.example include/secrets.h
# Editar WiFi, API keys, OTA pub key

# 6. Desarrollar tus módulos en src/ + include/
# Seguir patrón: 1 clase/archivo, dominio separado, feature flags

# 7. Commit + Release propio
git tag -a v1.0.0 -m "MiProyecto v1.0.0"
git push origin main --tags
```

---

## 7. Boards Soportados (platformio.ini envs)

| Env | Board | Flash | PSRAM | Ethernet | Uso Típico |
|-----|-------|-------|-------|----------|------------|
| `esp32doit-devkit-v1` | ESP32 DevKit V1 | 4MB | No | LAN8720A/W5500 | **Default**, desarrollo general |
| `esp32dev` | ESP32 Genérico | 4MB | No | LAN8720A/W5500 | PCBs custom ESP32 clásico |
| `esp32-wrover-kit` | ESP32-WROVER-KIT | 4MB | 4MB | LAN8720A | Desarrollo con PSRAM |
| `esp32-s3-devkitc-1` | ESP32-S3 DevKitC-1 | 8MB | 2MB | W5500 | USB OTG, Matter, Thread |
| `esp32-s3-box` | ESP32-S3-Box | 16MB | 8MB | W5500 | HMI, voz, cámara |
| `esp32-c3-devkitm-1` | ESP32-C3 DevKitM-1 | 4MB | No | W5500 | Low power, RISC-V, Deep Sleep |
| `esp32-c3-supermini` | ESP32-C3 SuperMini | 4MB | No | W5500 | Ultra compacto, batería |
| `esp32-c6-devkitc-1` | ESP32-C6 DevKitC-1 | 4MB | No | W5500 | WiFi 6, Thread, Zigbee, Matter |
| `esp32-h2-devkitm-1` | ESP32-H2 DevKitM-1 | 4MB | No | W5500 | Thread, Zigbee, Matter, low power |
| `esp32-p4-function-ev-board` | ESP32-P4 EV Board | 8MB | No | Nativo | Alto rendimiento, dual ETH |

**Compilar para board específico:**
```bash
pio run -e esp32-s3-devkitc-1
pio run -e esp32-c3-devkitm-1
```

**Ver todos los envs:**
```bash
pio project config | grep "env:"
```

---

## 8. Ejemplos de Configuración por Caso de Uso

### 8.1 Estación Meteorológica (WiFi + BME280 + DS18B20 + MQTT)
```ini
[env:weather]
extends = env:esp32doit-devkit-v1
build_flags =
    ${env:esp32doit-devkit-v1.build_flags}
    -D BASE_USE_SENSOR_BME280=1
    -D BASE_USE_SENSOR_DS18B20=1
    -D BASE_USE_MQTT=1
    -D PROJECT_NAME="WeatherStation"
```

### 8.2 Gateway Industrial (Ethernet + Modbus RTU/TCP + CAN + MQTT)
```ini
[env:industrial]
extends = env:esp32doit-devkit-v1
build_flags =
    ${env:esp32doit-devkit-v1.build_flags}
    -D BASE_USE_ETHERNET=1
    -D BASE_USE_MODBUS=1
    -D BASE_USE_MODBUS_TCP=1
    -D BASE_USE_CAN=1
    -D BASE_USE_MQTT=1
    -D BASE_USE_ADS1115=1
    -D BASE_USE_MCP23017=1
    -D BASE_USE_PCF8574=1
    -D PROJECT_NAME="IndustrialGateway"
```

### 8.3 Sensor LoRaWAN (Deep Sleep + LoRa + BME280 + Solar)
```ini
[env:lora]
extends = env:esp32-c3-devkitm-1
build_flags =
    ${env:esp32-c3-devkitm-1.build_flags}
    -D BASE_USE_LORA=1
    -D BASE_USE_DEEP_SLEEP=1
    -D BASE_USE_SENSOR_ADC=1
    -D BASE_USE_SENSOR_SOLAR=1
    -D BASE_USE_SENSOR_BME280=1
    -D BASE_USE_WEB=0
    -D BASE_USE_WIFI=0
    -D BASE_USE_ETHERNET=0
    -D PROJECT_NAME="LoRaSensor"
```

### 8.4 Mesh ESP-NOW (Maestro Ethernet + Nodos C3)
```ini
[env:mesh-master]
extends = env:esp32doit-devkit-v1
build_flags =
    ${env:esp32doit-devkit-v1.build_flags}
    -D BASE_USE_MESH_ESPNOW=1
    -D BASE_USE_ETHERNET=1
    -D BASE_USE_WEB=1
    -D BASE_USE_MQTT=1

[env:mesh-node]
extends = env:esp32-c3-devkitm-1
build_flags =
    ${env:esp32-c3-devkitm-1.build_flags}
    -D BASE_USE_MESH_ESPNOW=1
    -D BASE_USE_WEB=0
    -D BASE_USE_ETHERNET=0
    -D BASE_USE_WIFI=1
    -D BASE_USE_SENSOR_BME280=1
    -D BASE_USE_SENSOR_DS18B20=1
    -D BASE_USE_DEEP_SLEEP=1
```

### 8.5 RTC (Tiempo Real)

```ini
# DS3231 I²C (recomendado por simplicidad)
build_flags = -D BASE_USE_RTC_DS3231=1

# DS3234 SPI (si bus SPI libre)
build_flags = -D BASE_USE_RTC_DS3234=1 -D PIN_RTC_CS=10

# PCF2129 SPI (ultra-bajo consumo)
build_flags = -D BASE_USE_RTC_PCF2129=1 -D PIN_RTC_CS=10

# DS1305 SPI (con trickle charger)
build_flags = -D BASE_USE_RTC_DS1305=1 -D PIN_RTC_CS=10

# DS1302 SPI (3-wire, legado)
build_flags = -D BASE_USE_RTC_DS1302=1 \
              -D PIN_RTC_DS1302_RST=4 -D PIN_RTC_DS1302_CLK=5 -D PIN_RTC_DS1302_DAT=6
```

### 8.6 ADC SPI (MCP3008/MCP3208)

```ini
# MCP3008 10-bit 8 canales
build_flags = -D BASE_USE_MCP3008=1 -D PIN_ADC_SPI_CS=10

# MCP3208 12-bit 8 canales (mayor resolución)
build_flags = -D BASE_USE_MCP3208=1 -D PIN_ADC_SPI_CS=10
```

### 8.7 Expansores con Interrupciones

```ini
# MCP23S17 con interrupciones INTA/INTB
build_flags = -D BASE_USE_MCP23S17=1 -D BASE_USE_MCP23S17_IRQ=1 \
              -D PIN_MCP23S17_INTA=4 -D PIN_MCP23S17_INTB=5

# 74HC165 en cascada (ej: 3 chips = 24 entradas)
build_flags = -D BASE_USE_SHIFT=1 -D BASE_USE_74HC165_CASCADE=1
```

---

## 9. OTA (Actualización de Firmware)

### 9.1 Desde Dashboard Web
1. Abrir `http://<IP>/` → **Sistema** → **OTA**
2. Subir `.bin` o verificar releases GitHub
3. Click **Actualizar** → Esperar → Reinicio automático

### 9.2 Desde API (Script/CI)
```bash
# Verificar release
curl -X POST http://<IP>/api/v1/ota/check \
  -H "X-API-Key: $BASE_SERVER_KEY" \
  -H "Content-Type: application/json" \
  -d '{"board_id": "esp32doit-devkit-v1"}'

# Subir binario firmado
curl -X POST http://<IP>/api/v1/ota \
  -H "X-API-Key: $BASE_SERVER_KEY" \
  -H "X-SHA256: $(sha256sum firmware.bin | cut -d' ' -f1)" \
  -H "X-Signature: $(openssl dgst -sha256 -sign ota_key.pem -binary firmware.bin | base64 -w0)" \
  -F "firmware=@firmware.bin"
```

### 9.3 Generar Claves OTA
```bash
# Clave privada (guardar SEGURA - solo para firmar)
openssl ecparam -genkey -name prime256v1 -noout -out ota_key.pem

# Clave pública (poner en secrets.h → OTA_PUB_KEY)
openssl ec -in ota_key.pem -pubout -out ota_pubkey.pem
cat ota_pubkey.pem  # Copiar contenido a secrets.h
```

---

## 10. Documentación Local

```bash
# Build estático
python -m mkdocs build
# Output: site/

# Servir local (live reload)
python -m mkdocs serve
# http://127.0.0.1:8000
```

---

## 11. Testing

```bash
# Tests unitarios (Unity)
pio test

# Tests en target nativo (Linux/macOS)
pio test -e native

# Tests en hardware específico
pio test -e esp32doit-devkit-v1
```

---

## 12. Release Checklist (Pre-Entrega)

```bash
# 1. Validar config
python scripts/validate_config_master.py include/config_master.h

# 2. Compilar multi-env (mínimo 3)
pio run -e esp32doit-devkit-v1 -e esp32-s3-devkitc-1 -e esp32-c3-devkitm-1

# 3. Tests
pio test

# 4. Docs
python -m mkdocs build

# 5. Bump versión en include/core/Version.hpp
# 6. CHANGELOG.md actualizado
# 7. Commit + Tag + Push + Release GitHub
```

---

## 13. Troubleshooting Común

| Problema | Solución |
|----------|----------|
| **Error: `BASE_FW_VERSION` not defined** | Verificar `include/core/Version.hpp` existe y tiene `BASE_FW_VERSION` |
| **Error: pines duplicados** | `python scripts/validate_config_master.py include/config_master.h` → corregir `config_master.h` |
| **WiFi no conecta** | Verificar `secrets.h` tiene `WIFI_SSID`/`WIFI_PASS` correctos; RSSI > -80dBm |
| **Ethernet no link** | Verificar PHY (LAN8720A vs W5500), pines RMII/SPI en `config_master.h`, cable |
| **OTA falla verificación** | Verificar `X-SHA256` y `X-Signature` correctos; clave pública en `secrets.h` coincide con privada |
| **mkdocs build falla** | Verificar `mkdocs.yml` navigation apunta a archivos existentes; `pip install mkdocs-material` |
| **Compilación lenta** | Usar `pio run -j 4` (paralelo); cache PIO en `~/.platformio/.cache` |

---

## 14. Recursos y Referencias

| Recurso | URL |
|---------|-----|
| **Repo GitHub** | https://github.com/AlessandroKlein/ESP32-Base |
| **Releases** | https://github.com/AlessandroKlein/ESP32-Base/releases |
| **Issues** | https://github.com/AlessandroKlein/ESP32-Base/issues |
| **Docs (GitHub Pages)** | https://alessandroklein.github.io/ESP32-Base/ |
| **PlatformIO Registry** | https://registry.platformio.org/libraries/alessandroklein/ESP32-Base |
| **REGLAS-MAESTRO** | `REGLAS-MAESTRO-DESARROLLO.md` (raíz) |
| **Arquitectura** | `docs/ARCHITECTURE.md` |
| **Design System** | `docs/DESIGN_SYSTEM.md` |
| **Roadmap** | `docs/MEJORAS.md` |

---

## 15. Próximos Pasos Recomendados

1. **Leer** `docs/ARCHITECTURE.md` — Entender capas y módulos
2. **Leer** `docs/REGLAS-DE-TRABAJO.md` — Flujo de desarrollo obligatorio
3. **Leer** `docs/VERSIONADO.md` — SemVer, commits, releases
4. **Explorar** `include/base/core_hooks.h` — 14 hooks para extender
5. **Crear** tu primer proyecto derivado (Opción A o B)
6. **Activar** sensores/buses que necesites via `build_flags`
7. **Contribuir** — PRs bienvenidos para drivers, fixes, docs

---

**¡Listo!** 🎉 Tu firmware base está configurado. Ahora construye tu aplicación sobre los hooks de dominio.

> **Principio guía:** *La base provee infraestructura; tú provees el dominio. Extender vía hooks, no modificar la base.*