# MEJORAS — Roadmap 9 Fases + Definition of Done

> **Versión:** 1.0 | **Fecha:** 2026-12-13 | **Estado:** Base (v0.13.0)
> **Objetivo:** Completar infraestructura base → features avanzadas → producción enterprise

---

## Resumen de Fases

| Fase | Nombre | Estado | DoD Completado |
|------|--------|--------|----------------|
| 1 | **Infraestructura Base** | ✅ **COMPLETADA** | 100% |
| 2 | **Core Runtime** | ⏳ Pendiente | 0% |
| 3 | **Red y Conectividad** | ⏳ Pendiente | 0% |
| 4 | **Web Local y API** | ⏳ Pendiente | 0% |
| 5 | **Almacenamiento y Históricos** | ⏳ Pendiente | 0% |
| 6 | **Sensores y Actuadores** | ⏳ Pendiente | 0% |
| 7 | **Publicadores y Alarmas** | ⏳ Pendiente | 0% |
| 8 | **Buses Industriales y Mesh** | ⏳ Pendiente | 0% |
| 9 | **Producción y Enterprise** | ⏳ Pendiente | 0% |

---

## Fase 1: Infraestructura Base ✅ COMPLETADA (v0.13.0)

**Objetivo:** Todos los archivos obligatorios del proyecto presentes y validados.

| Item | DoD | Estado |
|------|-----|--------|
| `include/core/Version.hpp` | Fuente de verdad versión | ✅ |
| `include/hw/HwProfile.hpp` | Perfil hardware base | ✅ |
| `platformio.ini` | 10+ envs, build_flags, lib_deps | ✅ |
| `include/config_master.h` | Pines/I2C validados compile-time | ✅ |
| `include/secrets.h` | Plantilla credenciales (gitignored) | ✅ |
| `docs/DESIGN_SYSTEM.md` | Sistema visual completo | ✅ |
| `docs/ARCHITECTURE.md` | Arquitectura técnica | ✅ |
| `docs/UI_GUIDELINES.md` | Guías UI/UX | ✅ |
| `docs/REGLAS-DE-TRABAJO.md` | Flujo desarrollo + DoD | ✅ |
| `docs/VERSIONADO.md` | SemVer + commits + releases | ✅ |
| `docs/CHANGELOG.md` | Keep a Changelog v0.13.0 | ✅ |
| `mkdocs.yml` | Navegación completa | ✅ |
| `firmware_manifest.json` | Template OTA | ✅ |
| Validación `config_master.h` | `python scripts/validate_config_master.py` | ✅ |
| Compilación base | `pio run -e esp32doit-devkit-v1` | ✅ |
| mkdocs build | `python -m mkdocs build` | ✅ |

---

## Fase 2: Core Runtime

**Objetivo:** Módulos core robustos, probados y documentados.

| Módulo | DoD | Estado |
|--------|-----|--------|
| `SemaCore` | Singleton, setup/loop orquestado, error handling | ⏳ |
| `ModuleRegistry` | Registro automático, lifecycle (install→deinit), prioridades | ⏳ |
| `ConfigManager` | Schema versionado, transaccional, hot-reload, NVS+LittleFS | ⏳ |
| `EventBus` | Pub/sub thread-safe, filtrado por tipo, history buffer | ⏳ |
| `Scheduler` | FreeRTOS tasks, watchdog integration, task monitoring | ⏳ |
| `Watchdog` | HW + SW WDT, health reporting, panic handling | ⏳ |
| `HealthMonitor` | Heap, CPU, WiFi, MQTT, sensors, uptime, thresholds | ⏳ |
| `PowerManager` | Deep sleep, light sleep, wake sources, battery monitor | ⏳ |
| `Time` | NTP, timezone, DST, RTC sync, drift correction | ⏳ |
| `Calibration` | Two-point, multi-point, persistence, apply functions | ⏳ |
| `GpioManager` | Input/output/interrupt, debounce, matrix keypad | ⏳ |
| Tests unitarios | >80% coverage core modules | ⏳ |

---

## Fase 3: Red y Conectividad

**Objetivo:** Conectividad robusta multi-transporte.

| Módulo | DoD | Estado |
|--------|-----|--------|
| `WiFiManager` | STA/AP, scan, reconnect backoff, mDNS, captive portal, WPA3 | ⏳ |
| `EthernetManager` | LAN8720A RMII + W5500 SPI, auto-detect, link monitoring | ⏳ |
| `MQTT` | 3.1.1/5.0, TLS, QoS 0/1/2, LWT, retained, auto-reconnect | ⏳ |
| `HTTP Client` | Pool, keep-alive, timeouts, redirect, chunked, mTLS | ⏳ |
| `WebSocket Client` | Auto-reconnect, ping/pong, binary/text, fragmentation | ⏳ |
| `mDNS` | Service discovery, hostname, TXT records, conflict resolution | ⏳ |
| `NetworkManager` | Failover WiFi↔Eth, priority, metrics, captive portal fallback | ⏳ |
| Tests integración | WiFi/ETH/MQTT en 3+ boards | ⏳ |

---

## Fase 4: Web Local y API

**Objetivo:** Dashboard completo, API REST v1, OTA seguro, Auth RBAC.

| Feature | DoD | Estado |
|---------|-----|--------|
| Dashboard PROGMEM | Dark/light, i18n, responsive, <80KB gzipped | ⏳ |
| REST API `/api/v1/*` | Status, config, sensors, history, OTA, system | ⏳ |
| WebSocket `/ws` | Live measurements, events, status, auth | ⏳ |
| Auth | API Key header, session cookie, RBAC 4 roles | ⏳ |
| OTA Seguro | SHA-256 + ECDSA/P-256, dual partition, rollback auto | ⏳ |
| Config Web | Pin config (si PINS_FROM_FILE=0), sensor config, network | ⏳ |
| Firmware UI | Upload, progress, verify, rollback button | ⏳ |
| Diagnostics | Heap, tasks, WiFi scan, ping, speed test, logs | ⏳ |
| Tests E2E | Playwright/Cypress en dashboard | ⏳ |

---

## Fase 5: Almacenamiento y Históricos

**Objetivo:** Persistencia confiable, series temporales, backup/restore.

| Módulo | DoD | Estado |
|--------|-----|--------|
| `NvsStore` | Namespaced, typed, atomic, migration schema version | ⏳ |
| `HistoryStore` | LittleFS/SD/partition, downsample, retention, compression | ⏳ |
| `Storage` | Unified interface, backend auto-select, transactions | ⏳ |
| Backup/Restore | Config + calibration + history → JSON/CSV/zip | ⏳ |
| Migration | Schema vN → vN+1 automática en boot | ⏳ |
| Wear leveling | LittleFS config, partition sizing | ⏳ |
| Tests stress | 30 días continuo, power loss simulation | ⏳ |

---

## Fase 6: Sensores y Actuadores

**Objetivo:** Framework de sensores extensible, 20+ drivers, calibración.

| Sensor/Driver | DoD | Estado |
|---------------|-----|--------|
| `SensorManager` | Factory, registry, periodic read, error handling | ⏳ |
| I2C: BME280, BMP280, SHT31, SHT40, AHT20, BH1750, SCD30, HDC1080, CCS811, SGP30, VEML6075, AS3935 | Drivers probados, calibración, multi-addr | ⏳ |
| OneWire: DS18B20 | Parasite/power, multi-drop, CRC, resolution | ⏳ |
| ADC: Battery, Solar, CO, WindDir, S12SD | Attenuation, calibration, moving average | ⏳ |
| PCNT: Rain, WindSpeed | Filter, debounce, overflow handling | ⏳ |
| UART: PMS5003, Modbus, Zigbee | Frame parsing, checksum, timeout | ⏳ |
| SPI: AS3935 | Interrupt, noise floor, dist estimation | ⏳ |
| Expanders: ADS1115, MCP23017, PCF8574, PCA9685, TCA9548A, SC16IS752, SC18IS602B, MAX14830 | Full register access, interrupt | ⏳ |
| Derivadas | Dew point, heat index, wind chill, VPD, GDD | ⏳ |
| Tests hardware | Cada driver en 2+ boards físicos | ⏳ |

---

## Fase 7: Publicadores y Alarmas

**Objetivo:** Publicación confiable multi-backend, alarmas configurables.

| Feature | DoD | Estado |
|---------|-----|--------|
| `PublisherManager` | Store&Forward queue 5000, exponential retry, persistence | ⏳ |
| HTTP Publisher | Webhook, batch, custom headers, auth, mTLS | ⏳ |
| MQTT Publisher | Topic templates, QoS, retain, LWT, JSON/Protobuf | ⏳ |
| Weather Services | WU, Windy, OWM, WeatherCloud, ThingSpeak, Blynk, InfluxDB | ⏳ |
| `RuleEngine` | Threshold, rate-of-change, composite, hysteresis, severity | ⏳ |
| `EventLog` | LittleFS rotation, fingerprint dedup, export CSV/JSON | ⏳ |
| WebSocket Events | Real-time alarm/event push, filtering | ⏳ |
| Notification | Email, Telegram, Slack, Pushover (via webhook) | ⏳ |
| Tests chaos | Network partition, broker down, disk full | ⏳ |

---

## Fase 8: Buses Industriales y Mesh

**Objetivo:** Protocolos industriales maduros, mesh ESP-NOW escalable.

| Bus/Protocolo | DoD | Estado |
|---------------|-----|--------|
| CAN (TWAI) | Standard/extended, filters, loopback, bitrate config | ⏳ |
| Modbus RTU | Master/slave, coils/regs, isolated transceiver, CRC16 | ⏳ |
| Modbus TCP | Server/client, unit ID, concurrent connections | ⏳ |
| LoRa (RadioLib) | SX126x/SX127x, LoRaWAN (OTAA/ABP), duty cycle | ⏳ |
| Zigbee | Coordinator/router/end-device, ZCL clusters, OTA | ⏳ |
| BACnet/IP | Device, objects, services, COV, BBMD | ⏳ |
| Mesh ESP-NOW | Master (web+eth), slaves (C3/S2/S3), auto-route, offload | ⏳ |
| Tests interop | Con gateway comercial, broker MQTT, PLC Modbus | ⏳ |

---

## Fase 9: Producción y Enterprise

**Objetivo:** Listo para deployment masivo, compliance, observabilidad.

| Feature | DoD | Estado |
|---------|-----|--------|
| Provisioning | Zero-touch, QR code, BLE provisioning, fleet config | ⏳ |
| Fleet Management | Group config, staged rollout, canary, rollback | ⏳ |
| Observabilidad | Prometheus metrics, OpenTelemetry, structured logs | ⏳ |
| Security Hardening | Secure boot, flash encryption, JTAG disable, OTA signed | ⏳ |
| Compliance | CE/FCC pre-scan, RoHS, WEEE docs | ⏳ |
| Manufacturing | Jig test, calibration cert, serial number, MAC assign | ⏳ |
| Documentation | User manual, API reference, integration guide, FAQ | ⏳ |
| Support | Issue templates, troubleshooting guide, RMA flow | ⏳ |

---

## Métricas de Progreso

| Métrica | Target | Actual |
|---------|--------|--------|
| **Fases completadas** | 9/9 | 1/9 (11%) |
| **Tests unitarios** | >80% coverage | 0% |
| **Boards soportados** | 10+ | 10 (config only) |
| **Sensores drivers** | 25+ | 0 (framework only) |
| **Documentación páginas** | 20+ | 12 |
| **Tamaño firmware base** | <512KB | TBD |
| **Heap runtime** | <50KB | TBD |
| **Boot time** | <3s | TBD |

---

## Próximos Hitos (v0.14.0+)

| Versión | Target | Contenido |
|---------|--------|-----------|
| **v0.14.0** | 2027-01-15 | Fase 2: Core Runtime (SemaCore, ModuleRegistry, ConfigManager, EventBus, Scheduler) |
| **v0.15.0** | 2027-02-15 | Fase 3: Red (WiFiManager, EthernetManager, MQTT) |
| **v0.16.0** | 2027-03-15 | Fase 4: Web (Dashboard, REST API, WebSocket, Auth, OTA) |
| **v0.17.0** | 2027-04-15 | Fase 5: Storage (NvsStore, HistoryStore, Backup) |
| **v0.18.0** | 2027-05-15 | Fase 6: Sensores (SensorManager, 10+ drivers) |
| **v0.19.0** | 2027-06-15 | Fase 7: Publishers + Alarmas |
| **v0.20.0** | 2027-07-15 | Fase 8: Buses Industriales + Mesh |
| **v1.0.0** | 2027-09-01 | Fase 9: Producción + Enterprise (GA) |

---

## Notas

- **DoD = Definition of Done** — Ver `REGLAS-DE-TRABAJO.md` checklist completo (15 items)
- Cada fase **requiere** pasar checklist pre-entrega antes de merge a `main`
- Versiones **menores (MINOR)** por fase completada; **patches** para fixes dentro de fase
- `MEJORAS.md` se actualiza **al completar cada fase** y al cambiar estado de items

---

**FIN — Roadmap vivo. Actualizar al completar cada fase.**