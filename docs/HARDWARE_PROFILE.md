# Hardware Profile — contrato del consumidor

> El archivo real es `include/hw/HwProfile.hpp` **del proyecto consumidor**. ESP32-Base 0.14.1 no distribuye ese header.

## Responsabilidad

El perfil define identidad de board, memoria, capacidades, pines y Ethernet. `include/base/board_config.h` lo descubre mediante `__has_include`; cada default Base está protegido por `#ifndef`, de modo que las definiciones del consumidor ganan.

Ejemplo mínimo:

```cpp
#pragma once

#define BASE_BOARD_ID "mi-pcb-v1"
#define BASE_FLASH_MB 16
#define BASE_PINS_FROM_FILE 1
#define BASE_USE_WEB 1
#define BASE_USE_ETHERNET 1
#define BASE_ETH_PHY_LAN8720A 0
#define BASE_ETH_PHY_W5500 1
#define BASE_ETH_SPI_HOST 2
#define BASE_ETH_SPI_SCK 18
#define BASE_ETH_SPI_MISO 19
#define BASE_ETH_SPI_MOSI 23
#define BASE_CS_ETHERNET_W5500 5
#define BASE_PIN_ETH_W5500_RST 14
#define BASE_PIN_ETH_W5500_IRQ 4
```

`BASE_NATIVE_ETH` se deriva de los selectores PHY. Si no se define ninguno, Base selecciona LAN8720A; definir solo `BASE_ETH_PHY_W5500=1` hace que LAN8720A reciba `0`. Sin un `BASE_NATIVE_ETH` explícito, la suma de selectores debe ser exactamente uno. Un selector definido como `0` permanece desactivado.

## Pines y configuración validada

`include/config_master.h.template` es la plantilla para crear el `include/config_master.h` del consumidor. Contiene pines, direcciones I²C, flags y validaciones `static_assert`; no es una configuración concreta que Base imponga. La compatibilidad modular (`BASE_PINS_FROM_FILE=0`) y PCB fija (`=1`) depende del perfil del consumidor.

## Capacidades disponibles en Base 0.14.x

| Familia | Implementación |
|---|---|
| RTC | DS3231 por I²C; DS3234, PCF2129/PCF2127 y DS1305/DS1306 por SPI; DS1302 por 3-wire |
| ADC SPI | MCP3008 de 10 bits y MCP3208 de 12 bits, ocho canales |
| Expansión GPIO | MCP23S17 con INTA/INTB y direccionamiento multi-chip; 74HC165 en cascada |
| Ethernet | LAN8720A nativa RMII o W5500 por SPI |

Estas capacidades se controlan con sus flags `BASE_USE_*` y permanecen desactivadas por defecto salvo que el consumidor las habilite.

## Referencias

- [Integración de consumidores](INTEGRATION.md)
- [PlatformIO](PLATFORMIO.md)
- [Arquitectura](ARCHITECTURE.md)
