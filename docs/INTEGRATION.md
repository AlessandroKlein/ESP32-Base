# Integración de ESP32-Base en un consumidor

> Versión de la librería: **0.14.1**. La versión del firmware la define siempre el consumidor.

## Dependencia inmutable

En el `platformio.ini` del proyecto consumidor:

```ini
[env:mi_board]
platform = espressif32
board = mi_board
framework = arduino
lib_deps =
    https://github.com/AlessandroKlein/ESP32-Base.git#v0.14.1
```

No uses `main`, una rama flotante ni una ruta local para producción. PlatformIO 6.2 clona el entorno de build para cada librería, pero no propaga de forma fiable el `CPPPATH` del proyecto. Por eso `library.json` declara `build.flags = "-I$PROJECT_DIR/include"`, que permite a Base encontrar los headers del consumidor al compilar.

## Headers que pertenecen al consumidor

El proyecto debe proporcionar estos archivos dentro de su propio `include/`:

| Archivo | Responsabilidad |
|---|---|
| `hw/HwProfile.hpp` | Identidad de board, pines, capacidades y selección de PHY |
| `core/Version.hpp` | `BASE_FW_VERSION`, revisión hardware, esquema y protocolo del firmware |
| `config_master.h` | Configuración validada del proyecto; se crea desde `include/config_master.h.template` |

Base no publica esos tres archivos concretos. `base/board_config.h` descubre `hw/HwProfile.hpp` y `core/Version.hpp` mediante `__has_include`, y respeta cualquier macro ya definida. El fallback `BASE_FW_VERSION` de Base no sustituye la versión que el firmware consumidor debe exportar.

## Selección de Ethernet

Los selectores son valores numéricos, no macros de sola presencia:

```cpp
#define BASE_ETH_PHY_LAN8720A 0
#define BASE_ETH_PHY_W5500 1
```

Debe quedar exactamente un selector activo cuando `BASE_NATIVE_ETH` no se define explícitamente. Si ambos selectores están ausentes, Base usa LAN8720A; si solo se define W5500, LAN8720A recibe `0`. `BASE_NATIVE_ETH` se deriva del selector. `src/core/EthernetManager.cpp` contiene la implementación LAN8720A/W5500 y se compila cuando `BASE_USE_ETHERNET=1`.

## Hooks de dominio

El consumidor registra sus implementaciones mediante `base::coreHooks()` y `base::CoreHooks`, declarados en `include/base/core_hooks.h`. Los hooks cubren creación y catálogo de sensores, reglas/calibraciones iniciales, magnitudes derivadas, pronóstico y JSON específico del dominio. Base mantiene el runtime, la configuración, la red, la web, el almacenamiento y los publicadores; el consumidor mantiene su dominio.

## Comprobación mínima

1. Compila un environment con web y Ethernet activados.
2. Compila otro con `BASE_USE_WEB=0` para detectar dependencias accidentales de la web.
3. Compila perfiles LAN8720A y W5500 por separado.
4. Comprueba que el binario informa la versión y `BASE_BOARD_ID` del consumidor, no los defaults de Base.
5. Empaqueta la librería con `pio pkg pack .` y verifica que no incluye los tres headers propios del consumidor.
