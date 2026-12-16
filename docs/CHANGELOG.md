# Changelog

All notable changes to this project will be documented in this format.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [v0.14.1] - 2026-12-15
### Added
- Restored `src/core/EthernetManager.cpp` using `BASE_*` macros for LAN8720A and W5500.
- Added the consumer integration contract and numeric, mutually exclusive Ethernet PHY selectors.

### Changed
- Aligned `library.json` with version 0.14.1 and removed its obsolete root `export` key.
- Documented that consumers own firmware identity, hardware profiles, PlatformIO environments, and documentation-site assets.
- Replaced malformed multi-directive lines in `config_master.h.template` with valid preprocessor directives.

### Removed
- Removed consumer-owned `include/core/Version.hpp`, `include/hw/HwProfile.hpp`, and `include/config_master.h`.
- Removed stale configuration and byte-identical architecture/UI documentation duplicates.

### Fixed
- Defining only `BASE_ETH_PHY_W5500=1` now selects W5500 without implicitly enabling LAN8720A.
- Declared the consumer include path in `library.json` so Base finds project-owned headers during its own compilation.

## [v0.14.0] - 2026-12-14
### Added
- **RTC Support** — Native drivers for 5 RTC chips via SPI/I²C: DS3231 (I²C), DS3234 (SPI), PCF2129/PCF2127 (SPI), DS1305/DS1306 (SPI), DS1302 (3-wire SPI). Features: time get/set, temperature reading, alarm support, trickle charger (DS1305/DS1306).
- **ADC SPI Support** — MCP3008 (10-bit, 8-ch) and MCP3208 (12-bit, 8-ch) native SPI drivers with channel selection and voltage reading.
- **74HC165 Cascade** — Daisy-chain support for multiple 74HC165 shift registers (unlimited chips, DOUT→DIN chain). New methods: `readWord()`, `readDword()`, `readCascade()`.
- **MCP23S17 Enhancements** — INTA/INTB interrupt support (mirror/open-drain/active-low configurable), multi-chip support (up to 8 chips per CS via SPI address 0x00-0x07).
- **Feature Flags** — 10 new `BASE_USE_*` flags in `board_config.h` for granular compilation.
- **Config Structs** — `RtcConfig`, `AdcSpiConfig` in `ConfigManager` with full JSON serialization/deserialization.
- **Documentation** — Updated `HARDWARE_PROFILE.md` (chip comparison tables), `config_master.h.template` (pins, validations, I²C addresses, flags), `GUIA.md` (usage examples for all new chips).

### Changed
- `ShiftRegisterManager` — Extended for cascade reading (backwards compatible).
- `Mcp23s17Manager` — Extended for interrupts and multi-chip (backwards compatible).
- `SemaCore` — Integrated `RtcManager` and `AdcSpiManager` with conditional compilation.

### Fixed
- LTO compatibility restored in `platformio.ini` (`-flto -fuse-linker-plugin`) — linking now delegates to consuming project's `main.cpp`.

### Security
- Compile-time pin/I2C collision validation extended for new RTC/ADC pins.

## [v0.13.0] - 2026-12-13
### Added
- `include/core/Version.hpp` — Single source of truth for firmware version (BASE_FW_VERSION, BASE_HW_VERSION, BASE_CONFIG_SCHEMA_VERSION, BASE_PROTOCOL_VERSION)
- `include/hw/HwProfile.hpp` — Hardware profile with board identity, flash size, Ethernet PHY selection, feature flags, pin mappings, I2C addresses
- `platformio.ini` — Complete build configuration with 10+ environments (esp32doit-devkit-v1, esp32dev, esp32-wrover-kit, esp32-s3-devkitc-1, esp32-s3-box, esp32-c3-devkitm-1, esp32-c3-supermini, esp32-c6-devkitc-1, esp32-h2-devkitm-1, esp32-p4-function-ev-board) plus example configs for weather station, industrial gateway, LoRa sensor, mesh master/node
- `include/config_master.h` — Validated hardware configuration copied from template with compile-time pin/I2C collision checks
- `include/secrets.h` — Secrets template for credentials (gitignored per .gitignore)
- `docs/DESIGN_SYSTEM.md` — Visual design system (dark OLED-first palette, typography, spacing, components, accessibility)
- `docs/ARCHITECTURE.md` — Technical architecture (layers, modules, SemaCore, ConfigManager, network, web, storage, alarms, publishers, buses, mesh, hooks)
- `docs/UI_GUIDELINES.md` — UI/UX guidelines (dashboard structure, navigation, sensor cards, forms, states, WebSocket, theming, i18n, accessibility, performance)
- `docs/REGLAS-DE-TRABAJO.md` — Development workflow, Definition of Done, pre-delivery checklist, coding rules, module architecture
- `docs/VERSIONADO.md` — Versioning policy (SemVer, conventional commits, release flow, CHANGELOG format, component versioning)
- `mkdocs.yml` — Documentation site configuration with Material theme and full navigation
- `firmware_manifest.json` — OTA firmware manifest template with SHA-256 placeholder

### Changed
- N/A (initial infrastructure completion)

### Fixed
- N/A

### Security
- `include/secrets.h` added to `.gitignore` to prevent credential leaks
- `.cursorignore` and `.aiignore` also exclude secrets

## [v0.12.0] - 2026-12-12
### Added
- Initial ESP32-Base library release
- Core modules: SemaCore (singleton orchestrator), ModuleRegistry (lifecycle management), ConfigManager (versioned schema, transactional, NVS+LittleFS), EventBus (pub/sub), Scheduler (FreeRTOS tasks)
- Network: WiFiManager (STA/AP, reconnect backoff, mDNS), EthernetManager (LAN8720A RMII / W5500 SPI), MQTT (3.1/5, TLS, QoS 1)
- Web: HttpServer (PROGMEM dashboard, REST API /api/v1/*, WebSocket /ws, Auth, OTA signed)
- Storage: NvsStore (small keys), HistoryStore (time-series, downsample, retention), Storage (unified interface)
- Sensors: SensorManager with factory pattern (I2C, OneWire, ADC, UART, SPI, PCNT, expanders)
- Publishers: PublisherManager with Store&Forward queue (5000 items), HttpPublisher, MqttPublisher, Weather publishers (WU, Windy, OWM, WeatherCloud, ThingSpeak, Blynk, InfluxDB)
- Alarms: RuleEngine (thresholds JSON), EventLog (LittleFS rotation), WebSocket events
- Industrial buses: CAN (TWAI), Modbus RTU/TCP, LoRa (RadioLib), Zigbee, BACnet/IP
- Mesh: ESP-NOW master (web+ethernet) / slave (sensors only) with offload
- Extensibility: 14 domain hooks via coreHooks() for derived projects

### Changed
- N/A (initial release)

### Fixed
- N/A

### Security
- OTA with SHA-256 + ECDSA/P-256 verification
- Dual partition OTA with automatic rollback (3 failed boots)
- mTLS optional for enterprise
- RBAC: viewer/operator/admin/central_server roles

---

## Release Notes Template

```markdown
## [vX.Y.Z] - YYYY-MM-DD
### Added
- Descripción de nueva funcionalidad

### Changed
- Descripción de cambio en comportamiento existente

### Deprecated
- Funcionalidad marcada para eliminación futura

### Removed
- Funcionalidad eliminada

### Fixed
- Bug corregido (ref #issue)

### Security
- Fix de vulnerabilidad
```