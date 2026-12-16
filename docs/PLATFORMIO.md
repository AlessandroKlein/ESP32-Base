# PlatformIO — consumo de ESP32-Base

> ESP32-Base **0.14.1** es una librería. Este repositorio contiene `library.json`, `include/` y `src/`; no contiene un `platformio.ini` ni environments de firmware.

## Configuración del consumidor

Cada proyecto define sus propios environments y la board que corresponda a su hardware:

```ini
[env:mi_board]
platform = espressif32
board = mi_board
framework = arduino
build_flags =
    -D BASE_USE_WEB=1
    -D BASE_USE_ETHERNET=1
    -D BASE_ETH_PHY_LAN8720A=0
    -D BASE_ETH_PHY_W5500=1
lib_deps =
    https://github.com/AlessandroKlein/ESP32-Base.git#v0.14.1
```

La configuración anterior es un ejemplo W5500, no una board incluida en Base. Los flags `BASE_USE_*` no activados toman los defaults neutros de `include/base/board_config.h`; el perfil del consumidor puede definirlos antes de que se apliquen esos defaults.

## Dependencias declaradas por la librería

`library.json` declara ArduinoJson, WebSockets, PubSubClient, ModbusMaster, RadioLib y las librerías de expansores/ADC que usa el código. PlatformIO las resuelve como dependencias de ESP32-Base; no hace falta duplicar esa lista en el consumidor.

## Visibilidad de headers

El `build.flags = "-I$PROJECT_DIR/include"` declarado en `library.json` permite que `__has_include` encuentre `hw/HwProfile.hpp` y `core/Version.hpp` del consumidor mientras compila la librería. PlatformIO 6.2 clona el entorno para cada librería, pero no propaga de forma fiable el `CPPPATH` del proyecto; por eso Base declara explícitamente ese flag y no vuelve a incluir copias propias de esos archivos.

## Comandos

Se ejecutan desde el proyecto consumidor:

```bash
pio run -e mi_board -j 1
pio test -e mi_board --without-uploading --without-testing
pio pkg list -e mi_board
```

Desde el clone de Base, el mantenedor puede inspeccionar el paquete:

```bash
pio pkg pack . -o dist/ESP32-Base-0.14.1.tar.gz
```

El paquete debe contener `include/base/` y `src/core/EthernetManager.cpp`, y no debe contener `include/core/Version.hpp`, `include/hw/HwProfile.hpp` ni `include/config_master.h`.
