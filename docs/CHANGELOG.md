# Changelog

All notable changes to this project will be documented in this format.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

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