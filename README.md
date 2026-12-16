# ESP32-Base

Librería base reutilizable para firmware **ESP32** (PlatformIO + framework Arduino).

Separa la infraestructura genérica (runtime, configuración, red, web local,
almacenamiento, alarmas, publicadores) de todo lo específico de cada proyecto
(sensores, lógica de dominio). Los consumidores la integran como librería
PlatformIO mediante una **versión inmutable por tag**.

## Qué incluye

- **Runtime modular**: `SemaCore` (singleton con `setup()`/`loop()`), `ModuleRegistry`,
  `Scheduler` + tareas, `EventBus` + `EventLog`.
- **Configuración**: `ConfigManager` (JSON en NVS, esquema versionado, pines por
  perfil de hardware).
- **Red**: `WiFiManager`, `EthernetManager` (LAN8720A nativa / W5500 SPI).
- **Buses**: `CanManager`, `ModbusManager`, `LoraManager`, `ZigbeeManager`.
- **Web local**: `HttpServer` (servida desde PROGMEM, dashboard + API REST `/api/v1/*`
  + WebSocket en vivo, auth `X-API-Key`, OTA).
- **Almacenamiento**: `NvsStore` (NVS), `HistoryStore` (SD + downsample).
- **Alarmas**: `RuleEngine` (reglas umbral → eventos).
- **Publicadores**: `HttpPublisher`, `MqttPublisher`, `PublisherManager`.
- **Infraestructura**: `Watchdog`, `HealthMonitor`, `PowerManager`,
  `CapabilityManager`, `Time`, `Calibration`, `GpioManager` (MCP23017),
  `ShiftRegisterManager`.
- **Modelo**: `Measurement` (medición + calidad).

## Cómo se consume

En `platformio.ini` del proyecto:

```ini
lib_deps =
    https://github.com/AlessandroKlein/ESP32-Base.git#v0.14.1
```

### Puntos de extensión (hooks de dominio)

La base no conoce los sensores ni la lógica de tu dominio. El proyecto registra
sus hooks en `base::coreHooks()` (ver `include/base/core_hooks.h`):

| Hook | Qué provee el proyecto |
|------|------------------------|
| `createSensor` | crear un sensor desde `SensorSpec` |
| `registerDefaultSensors` / `registerDefaultRules` / `registerDefaultCalibrations` | catálogo por defecto |
| `derivedConfigure` / `computeDerived` | magnitudes derivadas |
| `forecastAddSample` | muestras para predicción |
| `domainInit` | inicialización del dominio (p. ej. escaneo I²C) |
| `sensorCatalogJson` / `measurementLabelsJson` | catálogo y etiquetas para la web |
| `sensorsJson` / `forecastJson` / `windNorthJson` / `windResistorsJson` | endpoints de dominio |

### Perfil de hardware

La librería no contiene identidad, versión de firmware ni pines de una placa
concreta. El consumidor es la única fuente de `include/hw/HwProfile.hpp`,
`include/core/Version.hpp` e `include/config_master.h`; puede crear este último
desde `include/config_master.h.template`. `include/base/board_config.h` descubre
los dos primeros mediante `__has_include` y solo aplica defaults cuando el
consumidor no definió una macro. La versión **0.14.1** de la librería se declara
exclusivamente en `library.json`; `BASE_FW_VERSION` sigue siendo la versión del
firmware consumidor.

## Estructura

```
library.json                    # versión y dependencias de la librería
include/base/board_config.h    # defaults de pines/features (__has_include)
include/base/core_hooks.h      # puntos de extensión de dominio
include/config_master.h.template # plantilla para el consumidor
include/core/...               # runtime, config, red, web, storage, alarmas, publishers
src/core/...                   # implementaciones, incluido EthernetManager
docs/INTEGRATION.md            # contrato de integración del consumidor
```

## Licencia

MIT. Ver [LICENSE](LICENSE).
