# Versiones de librería y firmware

## Versión de ESP32-Base

La única fuente de la versión de la librería es `library.json`:

```json
{
  "name": "ESP32-Base",
  "version": "0.14.1"
}
```

Base no contiene `include/core/Version.hpp`: ese archivo describe el firmware consumidor y no debe colisionar con el header del proyecto.

## Versión del firmware consumidor

Cada consumidor proporciona `include/core/Version.hpp` y define sus valores:

```cpp
#pragma once

#define BASE_FW_VERSION "1.2.3"
#define BASE_HW_VERSION "rev0"
#define BASE_CONFIG_SCHEMA_VERSION 1
#define BASE_PROTOCOL_VERSION 1
```

`base/board_config.h` incluye ese archivo mediante `__has_include`. Sus fallbacks existen solo para que la librería pueda compilarse sin un perfil; un firmware real debe definir su propia identidad y versión. El fallback `BASE_FW_VERSION="0.14.1"` no convierte la versión de Base en la versión del firmware consumidor.

## Política SemVer

| Componente | Cuándo incrementar |
|---|---|
| MAJOR | Cambio incompatible de API pública o contrato de consumidor |
| MINOR | Nueva funcionalidad compatible |
| PATCH | Correcciones internas o de integración sin romper compatibilidad |

Un cambio de `BASE_CONFIG_SCHEMA_VERSION` exige migración de configuración. Un cambio de `BASE_PROTOCOL_VERSION` cambia la compatibilidad del protocolo. Ambos valores pertenecen al firmware consumidor.

## Referencias

- [Integración](INTEGRATION.md)
- [Changelog](CHANGELOG.md)
- [Versionado](VERSIONADO.md)
