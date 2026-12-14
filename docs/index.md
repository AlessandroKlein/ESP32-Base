# ESP32-Base

> **Librería base reutilizable para firmware ESP32 (PlatformIO + Arduino)**

---

## Descripción

ESP32-Base es una librería base completa y modular para desarrollar firmware ESP32 profesional. Proporciona una arquitectura robusta, configuración centralizada, conectividad multi-protocolo, interfaz web local, almacenamiento persistente y extensibilidad mediante hooks de dominio.

---

## Características Principales

| Capa | Módulos |
|------|---------|
| **Core** | SemaCore, ModuleRegistry, ConfigManager, EventBus, Scheduler, Watchdog, HealthMonitor, PowerManager, Time, Calibration, GpioManager |
| **Network** | WiFiManager, EthernetManager (LAN8720A/W5500), MQTT, mDNS |
| **Web** | HttpServer (Dashboard PROGMEM, REST API `/api/v1/*`, WebSocket `/ws`, Auth RBAC, OTA firmado) |
| **Storage** | NvsStore (NVS), HistoryStore (LittleFS), Storage (interfaz unificada) |
| **Sensors** | SensorManager con factory pattern (I2C, OneWire, ADC, UART, SPI, PCNT, expansores) |
| **Publishers** | PublisherManager Store&Forward, HttpPublisher, MqttPublisher, Weather services (7) |
| **Alarms** | RuleEngine (umbrales JSON), EventLog (LittleFS rotación), WebSocket events |
| **Buses** | CAN (TWAI), Modbus RTU/TCP, LoRa (RadioLib), Zigbee, BACnet/IP |
| **Mesh** | ESP-NOW master/slave con offload |

---

## Inicio Rápido

```bash
# 1. Clonar
git clone https://github.com/AlessandroKlein/ESP32-Base.git
cd ESP32-Base

# 2. Configurar credenciales
cp include/secrets.h.example include/secrets.h
# Editar include/secrets.h con tu WiFi y API keys

# 3. Compilar (board por defecto: ESP32 DevKit V1 DOIT)
pio run -e esp32doit-devkit-v1

# 4. Subir al dispositivo
pio run -e esp32doit-devkit-v1 -t upload

# 5. Acceder al dashboard
# http://<IP_DISPOSITIVO>/
```

---

## Boards Soportados

| Env PlatformIO | Board | Flash | PSRAM | Ethernet |
|----------------|-------|-------|-------|----------|
| `esp32doit-devkit-v1` | DOIT DevKit V1 | 4MB | No | LAN8720A/W5500 |
| `esp32dev` | ESP32 Genérico | 4MB | No | LAN8720A/W5500 |
| `esp32-wrover-kit` | ESP32-WROVER-KIT | 4MB | 4MB | LAN8720A |
| `esp32-s3-devkitc-1` | ESP32-S3 DevKitC-1 | 8MB | 2MB | W5500 |
| `esp32-s3-box` | ESP32-S3-Box | 16MB | 8MB | W5500 |
| `esp32-c3-devkitm-1` | ESP32-C3 DevKitM-1 | 4MB | No | W5500 |
| `esp32-c3-supermini` | ESP32-C3 SuperMini | 4MB | No | W5500 |
| `esp32-c6-devkitc-1` | ESP32-C6 DevKitC-1 | 4MB | No | W5500 |
| `esp32-h2-devkitm-1` | ESP32-H2 DevKitM-1 | 4MB | No | W5500 |
| `esp32-p4-function-ev-board` | ESP32-P4 EV Board | 8MB | No | Dual MAC |

---

## Documentación

| Guía | Descripción |
|------|-------------|
| [Guía Rápida](GUIA.md) | Instalación, configuración, ejemplos |
| [Arquitectura](ARCHITECTURE.md) | Capas, módulos, patrones, hooks |
| [Sistema Visual](DESIGN_SYSTEM.md) | Paleta, tipografía, componentes, temas |
| [Guías UI/UX](UI_GUIDELINES.md) | Dashboard, navegación, formularios, accesibilidad |
| [Reglas de Trabajo](REGLAS-DE-TRABAJO.md) | Flujo desarrollo, DoD, checklist |
| [Versionado](VERSIONADO.md) | SemVer, commits, releases, CHANGELOG |
| [Roadmap](MEJORAS.md) | 9 fases + Definition of Done |
| [Changelog](CHANGELOG.md) | Historial de versiones |
| [Pines por Board](PINES-POR-BOARD.md) | Mapeo GPIO por entorno PlatformIO |

---

## Configuración

La configuración hardware está centralizada en `include/config_master.h` con validaciones en tiempo de compilación:

```cpp
// Pines
#define PIN_I2C_SDA       21
#define PIN_I2C_SCL       22
#define PIN_ONEWIRE       27

// Features
#define USE_ETHERNET      1
#define USE_WIFI          1
#define USE_MQTT          1
#define USE_SENSOR_BME280 1
```

Validar antes de compilar:
```bash
python scripts/validate_config_master.py include/config_master.h
```

---

## Versionado

- **Fuente de verdad:** `include/core/Version.hpp` (`BASE_FW_VERSION`)
- **Política:** [SemVer](VERSIONADO.md) + [Conventional Commits](VERSIONADO.md#3-convenciones-de-commit-conventional-commits)
- **CHANGELOG:** [Keep a Changelog](CHANGELOG.md)

---

## Licencia

MIT — Ver [LICENSE](../LICENSE)

---

## Enlaces

- **GitHub:** https://github.com/AlessandroKlein/ESP32-Base
- **Releases:** https://github.com/AlessandroKlein/ESP32-Base/releases
- **Issues:** https://github.com/AlessandroKlein/ESP32-Base/issues
- **Docs (GitHub Pages):** https://alessandroklein.github.io/ESP32-Base/
- **PlatformIO Registry:** https://registry.platformio.org/libraries/alessandroklein/ESP32-Base