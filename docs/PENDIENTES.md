# PENDIENTES — Backlog Priorizado

> **Versión:** 1.0 | **Fecha:** 2026-12-13 | **Estado:** Inicial (v0.13.0)
> **Orden:** Prioridad (P0=Crítico, P1=Alta, P2=Media, P3=Baja) → Fase → Esfuerzo

---

## Leyenda

| Prioridad | Significado | SLA |
|-----------|-------------|-----|
| **P0** | Bloquea release / seguridad / compilación | Inmediato |
| **P1** | Feature core / bug mayor / deuda técnica alta | < 1 sprint |
| **P2** | Mejora / feature secundaria / refactor | < 2 sprints |
| **P3** | Nice-to-have / docs / cleanup | Backlog |

| Esfuerzo | Días-hombre |
|----------|-------------|
| XS | < 1 |
| S | 1-2 |
| M | 3-5 |
| L | 5-10 |
| XL | > 10 |

---

## Backlog Activo

### P0 — Críticos (Bloquean v0.14.0+)

| ID | Título | Fase | Esfuerzo | Descripción | DoD |
|----|--------|------|----------|-------------|-----|
| P0-01 | Validar compilación multi-env | 1 | S | `pio run` en esp32doit-devkit-v1, esp32-s3-devkitc-1, esp32-c3-devkitm-1 | 3/3 envs compilan sin warnings |
| P0-02 | Validar config_master.h | 1 | XS | `python scripts/validate_config_master.py include/config_master.h` | Exit 0, 0 conflictos |
| P0-03 | mkdocs build sin errores | 1 | XS | `python -m mkdocs build` | Exit 0, site/ generado |
| P0-04 | Crear tests unitarios core | 2 | M | Unity tests para SemaCore, ModuleRegistry, ConfigManager, EventBus | >80% coverage core |
| P0-05 | Implementar SemaCore.setup/loop | 2 | M | Orquestación módulos, error handling, watchdog integration | Setup/loop funcional |
| P0-06 | Implementar ModuleRegistry | 2 | S | Registro automático, lifecycle, prioridades | Módulos se registran/arrancan |
| P0-07 | Implementar ConfigManager | 2 | L | Schema versionado, transaccional, NVS+LittleFS, hot-reload | Config persistente + hot-reload |

### P1 — Alta Prioridad (Core Runtime - Fase 2)

| ID | Título | Fase | Esfuerzo | Descripción | DoD |
|----|--------|------|----------|-------------|-----|
| P1-01 | EventBus thread-safe | 2 | S | Pub/sub, filtrado por tipo, history buffer | Eventos entre módulos |
| P1-08 | Scheduler FreeRTOS tasks | 2 | M | Task creation, monitoring, watchdog feeding | Tasks gestionadas |
| P1-09 | Watchdog HW + SW | 2 | S | Health reporting, panic handling | WDT no dispara en operación normal |
| P1-10 | HealthMonitor | 2 | M | Heap, CPU, WiFi, MQTT, sensors, uptime, thresholds | /api/v1/health completo |
| P1-11 | PowerManager | 2 | M | Deep/light sleep, wake sources, battery monitor | Sleep/wake funcional |
| P1-12 | Time (NTP, TZ, RTC) | 2 | S | Sync, drift correction, timezone DB | Timestamp correcto |
| P1-13 | Calibration (2-point, multi) | 2 | M | Persistencia, apply functions | Sensores calibrados |
| P1-14 | GpioManager | 2 | S | Input/output/interrupt, debounce, matrix | GPIOs gestionados |

### P1 — Alta Prioridad (Red - Fase 3)

| ID | Título | Fase | Esfuerzo | Descripción | DoD |
|----|--------|------|----------|-------------|-----|
| P1-15 | WiFiManager STA/AP | 3 | M | Scan, reconnect backoff, mDNS, captive portal, WPA3 | WiFi robusto |
| P1-16 | EthernetManager dual PHY | 3 | M | LAN8720A RMII + W5500 SPI, auto-detect, link monitor | ETH en ambos PHY |
| P1-17 | MQTT 3.1.1/5.0 | 3 | L | TLS, QoS 0/1/2, LWT, retained, auto-reconnect | MQTT confiable |
| P1-18 | HTTP Client pool | 3 | M | Keep-alive, timeouts, redirect, chunked, mTLS | HTTP eficiente |
| P1-19 | WebSocket Client | 3 | M | Auto-reconnect, ping/pong, binary/text | WS cliente |
| P1-20 | mDNS service discovery | 3 | S | Hostname, TXT records, conflict resolution | Descubrimiento local |
| P1-21 | NetworkManager failover | 3 | M | WiFi↔Eth priority, metrics, captive fallback | Failover automático |

### P1 — Alta Prioridad (Web - Fase 4)

| ID | Título | Fase | Esfuerzo | Descripción | DoD |
|----|--------|------|----------|-------------|-----|
| P1-22 | Dashboard PROGMEM | 4 | L | Dark/light, i18n, responsive, <80KB gzipped | Dashboard carga <200ms |
| P1-23 | REST API /api/v1/* | 4 | XL | Status, config, sensors, history, OTA, system | API completa documentada |
| P1-24 | WebSocket /ws live | 4 | M | Measurements, events, status, auth | Real-time funcional |
| P1-25 | Auth RBAC 4 roles | 4 | M | API Key, session cookie, viewer/operator/admin/central | Auth en todos endpoints |
| P1-26 | OTA Seguro ECDSA | 4 | L | SHA-256 + ECDSA/P-256, dual partition, rollback auto | OTA firmado + rollback |
| P1-27 | Config Web (pins, sensors) | 4 | M | Pin config (PINS_FROM_FILE=0), sensor config, network | Config por web |
| P1-28 | Diagnostics UI | 4 | S | Heap, tasks, WiFi scan, ping, speed test, logs | Diagnóstico completo |

### P1 — Alta Prioridad (Storage - Fase 5)

| ID | Título | Fase | Esfuerzo | Descripción | DoD |
|----|--------|------|----------|-------------|-----|
| P1-29 | NvsStore namespaced | 5 | S | Typed, atomic, migration schema version | NVS robusto |
| P1-30 | HistoryStore LittleFS | 5 | L | Downsample, retention, compression | Históricos confiables |
| P1-31 | Storage unified interface | 5 | M | Backend auto-select, transactions | API unificada |
| P1-32 | Backup/Restore | 5 | M | Config + cal + history → JSON/CSV/zip | Backup funcional |
| P1-33 | Schema migration auto | 5 | M | vN → vN+1 en boot | Migración transparente |

### P2 — Media Prioridad (Sensores - Fase 6)

| ID | Título | Fase | Esfuerzo | Descripción | DoD |
|----|--------|------|----------|-------------|-----|
| P2-01 | SensorManager factory | 6 | L | Registry, periodic read, error handling | Framework sensores |
| P2-02 | Drivers I2C (12+) | 6 | XL | BME280, BMP280, SHT31, SHT40, AHT20, BH1750, SCD30, HDC1080, CCS811, SGP30, VEML6075, AS3935 | 12 drivers probados |
| P2-03 | Drivers OneWire DS18B20 | 6 | M | Parasite/power, multi-drop, CRC, resolution | DS18B20 funcional |
| P2-04 | Drivers ADC (5+) | 6 | M | Battery, Solar, CO, WindDir, S12SD | ADC calibrado |
| P2-05 | Drivers PCNT (2) | 6 | S | Rain, WindSpeed, filter, debounce | PCNT funcional |
| P2-06 | Drivers UART (3+) | 6 | M | PMS5003, Modbus, Zigbee | UART parsing |
| P2-07 | Drivers SPI AS3935 | 6 | S | Interrupt, noise floor, dist estimation | AS3935 SPI |
| P2-08 | Drivers Expanders (8+) | 6 | XL | ADS1115, MCP23017, PCF8574, PCA9685, TCA9548A, SC16IS752, SC18IS602B, MAX14830 | Expanders completos |
| P2-09 | Derivadas (dew point, etc) | 6 | M | Heat index, wind chill, VPD, GDD | Magnitudes derivadas |

### P2 — Media Prioridad (Publishers + Alarmas - Fase 7)

| ID | Título | Fase | Esfuerzo | Descripción | DoD |
|----|--------|------|----------|-------------|-----|
| P2-10 | PublisherManager Store&Forward | 7 | L | Queue 5000, exponential retry, persistence | Publicación confiable |
| P2-11 | HTTP Publisher | 7 | M | Webhook, batch, custom headers, auth, mTLS | HTTP pub |
| P2-12 | MQTT Publisher | 7 | M | Topic templates, QoS, retain, LWT, JSON/Protobuf | MQTT pub |
| P2-13 | Weather Services (7) | 7 | L | WU, Windy, OWM, WeatherCloud, ThingSpeak, Blynk, InfluxDB | 7 servicios |
| P2-14 | RuleEngine thresholds | 7 | M | Threshold, rate-of-change, composite, hysteresis | Alarmas configurables |
| P2-15 | EventLog LittleFS | 7 | M | Rotation, fingerprint dedup, export CSV/JSON | Log persistente |
| P2-16 | WebSocket Events push | 7 | S | Real-time alarm/event, filtering | Eventos live |
| P2-17 | Notifications (4 canales) | 7 | M | Email, Telegram, Slack, Pushover via webhook | Notificaciones |

### P2 — Media Prioridad (Buses Industriales + Mesh - Fase 8)

| ID | Título | Fase | Esfuerzo | Descripción | DoD |
|----|--------|------|----------|-------------|-----|
| P2-18 | CAN TWAI | 8 | M | Standard/extended, filters, loopback, bitrate | CAN funcional |
| P2-19 | Modbus RTU Master/Slave | 8 | M | Coils/regs, isolated transceiver, CRC16 | Modbus RTU |
| P2-20 | Modbus TCP | 8 | M | Server/client, unit ID, concurrent | Modbus TCP |
| P2-21 | LoRa RadioLib | 8 | L | SX126x/SX127x, LoRaWAN OTAA/ABP, duty cycle | LoRaWAN |
| P2-22 | Zigbee | 8 | XL | Coordinator/router/end-device, ZCL, OTA | Zigbee stack |
| P2-23 | BACnet/IP | 8 | XL | Device, objects, services, COV, BBMD | BACnet |
| P2-24 | Mesh ESP-NOW | 8 | L | Master (web+eth), slaves (C3/S2/S3), auto-route, offload | Mesh escalable |

### P3 — Baja Prioridad / Nice-to-have (Fase 9 + Extras)

| ID | Título | Fase | Esfuerzo | Descripción |
|----|--------|------|----------|-------------|
| P3-01 | Provisioning zero-touch | 9 | XL | QR code, BLE provisioning, fleet config |
| P3-02 | Fleet Management | 9 | XL | Group config, staged rollout, canary, rollback |
| P3-03 | Prometheus metrics | 9 | L | /metrics endpoint, custom metrics |
| P3-04 | OpenTelemetry tracing | 9 | L | Distributed tracing, spans |
| P3-05 | Secure boot + flash encryption | 9 | L | Production security hardening |
| P3-06 | JTAG disable production | 9 | S | eFuse config |
| P3-07 | CE/FCC pre-scan docs | 9 | M | Compliance documentation |
| P3-08 | Manufacturing jig test | 9 | L | Calibration cert, serial, MAC assign |
| P3-09 | User manual + API reference | 9 | L | Complete documentation |
| P3-10 | Troubleshooting guide | 9 | M | Common issues, solutions |
| P3-11 | RMA flow documentation | 9 | S | Return process |
| P3-12 | Example projects (3+) | 2-8 | M | Weather station, industrial gateway, LoRa sensor |
| P3-13 | CI/CD GitHub Actions | 1 | M | Build matrix, test, release, deploy docs |
| P3-14 | pre_delivery_check.sh script | 1 | S | Automated 15-item checklist |
| P3-15 | PINES-POR-BOARD.md completo | 1 | S | Pin mapping table per env |

---

## Progreso por Fase

| Fase | Total | P0 | P1 | P2 | P3 | Completados | % |
|------|-------|----|----|----|----|-------------|---|
| 1: Infra Base | 15 | 3 | 0 | 0 | 12 | 15 | 100% |
| 2: Core Runtime | 13 | 4 | 7 | 0 | 2 | 0 | 0% |
| 3: Red | 7 | 0 | 7 | 0 | 0 | 0 | 0% |
| 4: Web/API | 7 | 0 | 7 | 0 | 0 | 0 | 0% |
| 5: Storage | 5 | 0 | 5 | 0 | 0 | 0 | 0% |
| 6: Sensores | 9 | 0 | 0 | 9 | 0 | 0 | 0% |
| 7: Pub/Alarmas | 7 | 0 | 0 | 7 | 0 | 0 | 0% |
| 8: Buses/Mesh | 7 | 0 | 0 | 7 | 0 | 0 | 0% |
| 9: Enterprise | 12 | 0 | 0 | 0 | 12 | 0 | 0% |
| **TOTAL** | **82** | **7** | **26** | **23** | **26** | **15** | **18%** |

---

## Próximos 5 Items a Atacar (Sprint Actual)

1. **P0-01** — Validar compilación multi-env (S)
2. **P0-02** — Validar config_master.h (XS)
3. **P0-03** — mkdocs build (XS)
4. **P0-04** — Tests unitarios core (M)
5. **P0-05** — SemaCore.setup/loop (M)

---

## Notas

- **PENDIENTES.md** se actualiza al: completar item, cambiar prioridad, añadir nuevo descubrimiento
- Referenciar en commits: `Closes P0-01`, `Refs P1-15`
- Revisar en cada planning de sprint (inicio de fase)
- Mover a `DUDAS-Y-DECISIONES.md` si requiere ADR antes de implementar

---

**FIN — Backlog vivo. Priorizar P0 → P1 → P2 → P3.**