# Version — Referencia de Versión del Firmware

> **Archivo real:** `../include/core/Version.hpp` (FUENTE DE VERDAD ÚNICA)

---

## Propósito

Define las macros de versión que usa TODO el código. `platformio.ini` inyecta `-D BASE_FW_VERSION="..."` al compilar.

---

## Estructura

```cpp
// SemVer: MAJOR.MINOR.PATCH
#define BASE_FW_VERSION        "0.13.0"

// Hardware / Board revision
#define BASE_HW_VERSION        "rev0"

// Schema version de configuración (NVS / LittleFS)
#define BASE_CONFIG_SCHEMA_VERSION 1

// Versión de protocolo (API / MQTT / OTA / WebSocket)
#define BASE_PROTOCOL_VERSION  1

// Build metadata (inyectado por platformio.ini si se desea)
#ifndef BASE_BUILD_TIMESTAMP
#define BASE_BUILD_TIMESTAMP   __DATE__ " " __TIME__
#endif
#ifndef BASE_GIT_COMMIT
#define BASE_GIT_COMMIT        "dev"
#endif
```

---

## Políticas de Versión

| Componente | Cuándo incrementar |
|------------|-------------------|
| **MAJOR** | Breaking changes en API pública / protocolo / almacenamiento |
| **MINOR** | Nuevas funcionalidades compatibles hacia atrás |
| **PATCH** | Bugfixes, mejoras internas, docs |

### Versiones Internas

| Macro | Qué cambia | Consecuencia |
|-------|-----------|-------------|
| `BASE_CONFIG_SCHEMA_VERSION` | Estructura config (campos nuevos/renombrados) | Migración NVS/LittleFS obligatoria |
| `BASE_PROTOCOL_VERSION` | Formato mensajes API/MQTT/OTA | Rompe compatibilidad cliente-servidor |

---

## Inyección en Build

`platformio.ini` inyecta la versión:
```ini
build_flags =
    -D BASE_FW_VERSION="0.13.0"
    -D BASE_HW_VERSION="rev0"
    ...
```

---

## Uso en Código

```cpp
#include "core/Version.hpp"

// En HttpServer.cpp
doc["firmware"] = BASE_FW_VERSION;
doc["hw"] = BASE_HW_VERSION;

// En OTA filename
String filename = "sema_" + String(BASE_FW_VERSION) + "_" + BASE_BOARD_ID + ".bin";
```

---

## Referencias

- [Versionado](VERSIONADO.md) — Política completa SemVer, commits, releases
- [Changelog](CHANGELOG.md) — Historial de versiones
- [Arquitectura](ARCHITECTURE.md#14-versionado-y-release)