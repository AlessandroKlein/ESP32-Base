# ARCHITECTURE BASE — Arquitectura Técnica ESP32-Base

> **Versión:** 1.0 | **Fecha:** 2026-12-12 | **Estado:** Base para proyectos derivados
> **Origen:** ESP32-Base `docs/ARCHITECTURE.md`

---

## 1. Visión General de Capas

```
┌─────────────────────────────────────────────────────────────┐
│                    PROYECTO DERIVADO (custom project)    │
│  Domain: Sensores específicos, Derivadas, Pronóstico, UI    │
├─────────────────────────────────────────────────────────────┤
│                         ESP32-Base (lib_deps)               │
│  ┌──────────┬──────────┬──────────┬──────────┬───────────┐  │
│  │  Core    │  Network │   Web    │ Storage  │ Infra     │  │
│  ├──────────┼──────────┼──────────┼──────────┼───────────┤  │
│  │SemaCore  │ WiFiMgr  │HttpServer│ NvsStore │ Watchdog  │  │
│  │ModuleReg │ EthMgr   │WS /api/v1│HistStore │ HealthMon │  │
│  │Scheduler │ MQTT     │Auth      │ Storage  │ PowerMgr  │  │
│  │EventBus  │          │OTA       │          │ Capability│  │
│  │ConfigMgr │          │          │          │ Time      │  │
│  │          │          │          │          │ Calibrat. │  │
│  │          │          │          │          │ GPIO/Shift│  │
│  └──────────┴──────────┴──────────┴──────────┴───────────┘  │
│  ┌──────────┬──────────┬──────────┬──────────┬───────────┐  │
│  │  Buses   │ Sensors  │ Publish  │ Alarms   │ Mesh      │  │
│  ├──────────┼──────────┼──────────┼──────────┼───────────┤  │
│  │ CAN      │ SensorMgr│ HttpPub  │ RuleEng  │ ESP-NOW   │  │
│  │ Modbus   │          │ MqttPub  │ EventLog │           │  │
│  │ LoRa     │          │ PubMgr   │          │           │  │
│  │ Zigbee   │          │          │          │           │  │
│  └──────────┴──────────┴──────────┴──────────┴───────────┘  │
├─────────────────────────────────────────────────────────────┤
│                    PLATFORMIO + ARDUINO-ESP32               │
│  FreeRTOS, ESP-IDF, mbedTLS, LittleFS, NVS                 │
└─────────────────────────────────────────────────────────────┘
```

---

## 2. Núcleo: `SemaCore` (Singleton)

```cpp
// Punto de entrada único del firmware
class SemaCore {
public:
    static SemaCore& instance();
    void setup();      // Inicializa TODOS los módulos registrados
    void loop();       // Ejecuta loop() de cada módulo + scheduler
private:
    ModuleRegistry modules_;
    Scheduler scheduler_;
    EventBus events_;
    ConfigManager config_;
    // ...
};
```

**Responsabilidades:**
- Orquestar `setup()`/`loop()` de módulos
- Gestionar ciclo de vida (install → configure → enable → start → loop → stop)
- Exponer APIs: `config()`, `events()`, `scheduler()`, `modules()`

---

## 3. Módulos: `ModuleRegistry` + `IModule`

```cpp
// Contrato estándar (include/core/Module.hpp)
class Module {
    virtual const char* id() const = 0;
    virtual const char* version() const = 0;
    virtual bool install() = 0;
    virtual bool configure() = 0;
    virtual bool enable() = 0;
    virtual void start() = 0;
    virtual void loop() = 0;
    virtual void stop() = 0;
    virtual bool disable() = 0;
    virtual void deinit() = 0;
};

// Registro automático vía hooks de dominio (coreHooks().domainInit)
ModuleRegistry::instance().registerModule(std::make_unique<SensorModule>());
ModuleRegistry::instance().registerModule(std::make_unique<PublishersModule>());
```

**Estados:** `Available → Installed → Configured → Enabled → Running → Disabled/Error`

---

## 4. Configuración: `ConfigManager`

- **Schema versionado** (`BASE_CONFIG_SCHEMA_VERSION`)
- **Transaccional:** validación previa + rollback automático
- **Persistencia:** NVS (claves pequeñas) + LittleFS (`/config.json` > 4 KB)
- **Hot reload:** cambios aplicados sin reiniciar (salvo pines/red)
- **API:** `GET/PUT /api/v1/config`, `POST /api/v1/config/*`

---

## 5. Red

| Módulo | Protocolo | Flags |
|--------|-----------|-------|
| `WiFiManager` | WiFi STA/AP, reconexión backoff, mDNS | `BASE_USE_WIFI` |
| `EthernetManager` | LAN8720A (RMII) / W5500 (SPI) | `BASE_USE_ETHERNET` + `BASE_ETH_PHY_*` |
| `MqttPublisher` | MQTT 3.1/5, TLS, QoS 1 | `BASE_USE_MQTT` |

---

## 6. Web Local (`HttpServer`)

| Capacidad | Endpoint / Feature |
|-----------|---------------------|
| **Dashboard** | `/` (PROGMEM, gzipped, dark/light, i18n) |
| **REST API** | `/api/v1/*` (status, config, sensors, history, OTA, etc.) |
| **WebSocket** | `/ws` (medidas live, eventos, estado) |
| **Auth** | `X-API-Key` (header) + Cookie session (login web) |
| **OTA** | `/api/v1/ota` (multipart, SHA-256 + ECDSA, rollback) |
| **OTA Seguro** | `X-Signature` (ECDSA/P-256), mTLS opcional |

---

## 7. Almacenamiento

| Clase | Backend | Uso |
|-------|---------|-----|
| `NvsStore` | NVS (ESP32) | Claves pequeñas, config, calibración |
| `HistoryStore` | LittleFS / SD / Flash partition | Series temporales, downsample, retención |
| `Storage` | Interfaz unificada | API común para ambos |

---

## 8. Alarmas y Eventos

```
RuleEngine (umbrales) → EventLog (LittleFS, rotación) → WebSocket /api/v1/events
                                    ↓
                              Publishers (HTTP/MQTT webhook)
```

- **Reglas:** JSON configurable (`sensor_id`, `measurement`, `operator`, `threshold`, `severity`)
- **Eventos:** `alarm` / `event` con `fingerprint` para deduplicación
- **Persistencia:** LittleFS, rotación por tamaño/tiempo

---

## 9. Publicadores

```
SensorManager → Measurement[] → PublisherManager → Cola Store&Forward (5000 items)
                                                    ↓
                                    ┌───────────────┼───────────────┐
                                    ▼               ▼               ▼
                              HttpPublisher   MqttPublisher   WeatherPublishers
                              (webhook)       (broker)        (WU, Windy, OWM...)
```

- **Store & Forward:** Cola asíncrona, reintento exponencial, persistencia
- **Multi-backend:** HTTP, MQTT, 7 servicios meteorológicos
- **Firma OTA:** Verificación ECDSA antes de flashear

---

## 10. Buses Industriales (Condicionales)

| Bus | Manager | Transceiver | Flag |
|-----|---------|-------------|------|
| CAN (TWAI) | `CanManager` | — | `BASE_USE_CAN` |
| Modbus RTU | `ModbusManager` | TD501D485H / SN65HVD75DR | `BASE_USE_MODBUS` |
| Modbus TCP | `ModbusTcpManager` | — | `BASE_USE_MODBUS_TCP` |
| LoRa | `LoraManager` (RadioLib) | SX126x/SX127x | `BASE_USE_LORA` |
| Zigbee | `ZigbeeManager` | EFR32 / CC2652 | `BASE_USE_ZIGBEE` |
| BACnet/IP | `BacnetManager` | — | `BASE_USE_BACNET` |

---

## 11. Mesh ESP-NOW

- **Maestro:** Web + Ethernet activos, coordina esclavos
- **Esclavos (C3/S2/S3):** Web/Ethernet OFF, solo sensores + ESP-NOW
- **Offload:** Esclavos publican → Maestro → Servidor Central
- **Flag:** `BASE_USE_MESH_ESPNOW`

---

## 12. Extensibilidad: Hooks de Dominio (`coreHooks()`)

El proyecto derivado implementa **solo** lo específico:

```cpp
// En main.cpp o SemaGlue.cpp del proyecto
base::coreHooks().createSensor = [](const SensorSpec& s) -> Sensor* {
    if (s.model == "BME280") return new Bme280Sensor(s);
    if (s.model == "DS18B20") return new Ds18b20Sensor(s);
    // ...
    return nullptr;
};

base::coreHooks().registerDefaultSensors = [](SensorManager& m) {
    m.registerSensor("EXT", "BME280", "I2C", {{"addr", "0x76"}});
    m.registerSensor("INT", "DS18B20", "OneWire", {{"pin", "27"}});
};

base::coreHooks().sensorsJson = [](const SemaCore& core, bool imperial) {
    // Genera JSON para /api/v1/sensors con magnitudes derivadas
};
```

**Hooks disponibles:** 14 (ver `include/base/core_hooks.h`)

---

## 13. Perfil de Hardware (`HwProfile.hpp` / `board_config.h`)

- **Identidad board:** `BASE_BOARD_ID` (ej: `esp32-wroom-4mb`, `esp32-s3-8mb`)
- **Features:** Flags `BASE_USE_*` (compilación condicional)
- **Pines:** Centralizados, validación `#error` en tiempo de compilación
- **Variantes:** `BASE_PINS_FROM_FILE=1` (PCB fijo) vs `0` (configurable web)

---

## 14. Versionado y Release

| Archivo | Qué define |
|---------|------------|
| `include/core/Version.hpp` | `BASE_FW_VERSION` (fuente de verdad) |
| `platformio.ini` | `-D BASE_FW_VERSION="X.Y.Z"` inyectado al build |
| `firmware_manifest.json` | SHA-256 + metadatos OTA |
| `CHANGELOG.md` | Keep a Changelog |

**Flujo:** Código → `pio run` → `Get-FileHash` → `CHANGELOG` → `tag` → `gh release` → Docs deploy

---

## 15. Uso en Proyectos Derivados

```ini
; platformio.ini del proyecto
lib_deps =
    https://github.com/AlessandroKlein/ESP32-Base.git#v0.11.0

; build_flags del proyecto activan lo que necesita
build_flags =
    -D BASE_USE_ETHERNET=1
    -D BASE_USE_SENSOR_BME280=1
    -D BASE_USE_SENSOR_DS18B20=1
    -D BASE_USE_MODBUS=1
```

```cpp
// main.cpp del proyecto
#include <SemaCore.hpp>
#include "SemaGlue.h"  // Implementa coreHooks()

void setup() {
    SemaCore::instance().setup();
}
void loop() {
    SemaCore::instance().loop();
}
```

---

**FIN — Esta arquitectura se hereda. Extender vía hooks, no modificar la base.**