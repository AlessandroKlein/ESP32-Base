# DUDAS Y DECISIONES — Architecture Decision Records (ADR)

> **Versión:** 1.1 | **Fecha:** 2026-12-15 | **Estado:** Vigente (v0.14.1)
> **Formato:** ADR (Architecture Decision Record) — Título, Contexto, Decisión, Consecuencias

---

## Índice de ADRs

| ID | Título | Estado | Fecha | Fase |
|----|--------|--------|-------|------|
| D-0001 | PSRAM obligatorio en boards base | 🟡 Abierta | 2026-12-13 | 2 |
| D-0002 | Partición OTA: factory + 2x OTA vs 2x OTA solo | 🟡 Abierta | 2026-12-13 | 2 |
| D-0003 | LittleFS vs SPIFFS para historial | ✅ Decidida | 2026-12-13 | 5 |
| D-0004 | Protocolo OTA: ECDSA vs Ed25519 | ✅ Decidida | 2026-12-13 | 4 |
| D-0005 | MQTT 5.0 vs 3.1.1 por defecto | 🟡 Abierta | 2026-12-13 | 3 |
| D-0006 | WebSocket: binary vs text para medidas | 🟡 Abierta | 2026-12-13 | 4 |
| D-0007 | Board por defecto: esp32doit-devkit-v1 | ✅ Decidida | 2026-12-13 | 1 |
| D-0008 | Ethernet PHY por defecto: LAN8720A nativa | ✅ Decidida | 2026-12-13 | 1 |
| D-0009 | Features core ON / sensores OFF por defecto | ✅ Decidida | 2026-12-13 | 1 |
| D-0010 | PINS_FROM_FILE=0 (web-configurable) por defecto | ✅ Decidida | 2026-12-13 | 1 |
| D-0011 | Idioma obligatorio: Español | ✅ Decidida | 2026-12-12 | 1 |
| D-0012 | Versionado: SemVer + Conventional Commits | ✅ Decidida | 2026-12-12 | 1 |
| D-0013 | Separación include/ vs src/ (1 clase/archivo) | ✅ Decidida | 2026-12-12 | 1 |
| D-0014 | Feature flags BASE_USE_* para todo | ✅ Decidida | 2026-12-12 | 1 |
| D-0015 | config_master.h como punto único configuración | ✅ Decidida | 2026-12-12 | 1 |
| D-0016 | Secrets en secrets.h + .gitignore | ✅ Decidida | 2026-12-12 | 1 |
| D-0017 | OTA firmado obligatorio (SHA-256 + ECDSA) | ✅ Decidida | 2026-12-12 | 1 |
| D-0018 | Dual partition OTA con rollback automático | ✅ Decidida | 2026-12-12 | 1 |
| D-0019 | RBAC 4 roles: viewer/operator/admin/central_server | ✅ Decidida | 2026-12-12 | 1 |
| D-0020 | Mesh ESP-NOW master/slave architecture | ✅ Decidida | 2026-12-12 | 8 |
| D-0021 | Domain hooks (coreHooks) para extensibilidad | ✅ Decidida | 2026-12-12 | 1 |
| D-0022 | Dark OLED-first design system | ✅ Decidida | 2026-12-12 | 1 |
| D-0023 | PROGMEM only para assets web | ✅ Decidida | 2026-12-12 | 1 |
| D-0024 | Documentación pública centralizada en Docs | ✅ Decidida | 2026-12-13 | 1 |
| D-0025 | PlatformIO environments pertenecen al consumidor | ✅ Decidida | 2026-12-13 | 1 |
| D-0026 | Headers de identidad pertenecen al consumidor | ✅ Decidida | 2026-12-15 | 1 |

---

## ADRs Detalladas

### D-0001: PSRAM obligatorio en boards base
**Estado:** 🟡 Abierta
**Fecha:** 2026-12-13
**Fase:** 2 (Core Runtime)

**Contexto:**
- ESP32-S3, ESP32-P4 tienen PSRAM integrado/octales
- ESP32 clásico, C3, C6, H2 pueden no tener PSRAM
- HistoryStore, buffers grandes, TLS se benefician de PSRAM
- ¿Exigir PSRAM en `platformio.ini` base o dejarlo opcional?

**Opciones:**
1. **Obligatorio:** `-DBOARD_HAS_PSRAM` en todos los envs, fail si no hay
2. **Opcional:** Detectar en runtime, degradar funcionalidad (buffers menores)
3. **Por board:** Solo envs con PSRAM lo habilitan (S3, P4, WROVER)

**Decisión:** *Pendiente — requiere testing de memory footprint sin PSRAM*

**Consecuencias:**
- Si obligatorio: limita boards compatibles (excluye C3, C6, H2, clásico sin PSRAM)
- Si opcional: código más complejo (paths condicionales), pero máximo compatibilidad

---

### D-0002: Partición OTA: factory + 2x OTA vs 2x OTA solo
**Estado:** 🟡 Abierta
**Fecha:** 2026-12-13
**Fase:** 2 (Core Runtime)

**Contexto:**
- Partición `factory` (1MB) = rescue firmware, nunca se actualiza por OTA
- Particiones `ota_0` + `ota_1` = alternan en cada OTA
- 4MB flash: factory(1MB) + ota_0(1.2MB) + ota_1(1.2MB) + nvs + spiffs ≈ ajustado
- 8MB+ flash: holgado

**Opciones:**
1. **Factory + 2x OTA:** Rescue firmware garantizado, menos espacio para app
2. **Solo 2x OTA:** Más espacio app (2x ~1.8MB en 4MB), sin rescue dedicado
3. **Factory min (256KB) + 2x OTA:** Commit minimal factory, más espacio app

**Decisión:** *Pendiente — requiere análisis de tamaño firmware real v0.14.0+*

**Consecuencias:**
- Factory + 2x OTA: más seguro para producción, firmware base ~1MB max
- Solo 2x OTA: permite firmware ~1.8MB, riesgo si ambas particiones corruptas

---

### D-0003: LittleFS vs SPIFFS para historial
**Estado:** ✅ Decidida: **LittleFS**
**Fecha:** 2026-12-13
**Fase:** 5 (Almacenamiento)

**Contexto:**
- SPIFFS: deprecated en ESP-IDF, sin wear leveling real, fragmentación
- LittleFS: wear leveling, power-loss resilience, directorios, mayor overhead RAM
- HistoryStore necesita: append-only, rotación, retención, downsample

**Decisión:** LittleFS (ya implementado en HistoryStore.cpp)

**Consecuencias:**
- + Wear leveling nativo, power-loss safe
- + Directorios para organización (logs/, history/, config/)
- - ~13KB RAM overhead vs ~3KB SPIFFS
- - Ligeramente más lento en writes pequeños

---

### D-0004: Protocolo OTA: ECDSA vs Ed25519
**Estado:** ✅ Decidida: **ECDSA/P-256 (prime256v1)**
**Fecha:** 2026-12-13
**Fase:** 4 (Web/API)

**Contexto:**
- ECDSA/P-256: soporte nativo mbedTLS/ESP-IDF, claves 64 bytes, firmware verification estándar
- Ed25519: claves 32 bytes, más rápido, pero requiere ESP-IDF 5.0+ y mbedTLS config extra
- Compatibilidad con herramientas existentes (openssl, PKI enterprise)

**Decisión:** ECDSA/P-256 (ASN.1 DER signature en header `X-Signature`)

**Consecuencias:**
- + Compatibilidad total ESP-IDF 4.x/5.x, mbedTLS, openssl
- + PKI enterprise estándar
- - Firma 64 bytes vs 32 bytes Ed25519 (negligible en OTA)
- - Ligeramente más lento verificación (aceptable)

---

### D-0005: MQTT 5.0 vs 3.1.1 por defecto
**Estado:** 🟡 Abierta
**Fecha:** 2026-12-13
**Fase:** 3 (Red)

**Contexto:**
- PubSubClient (Arduino) soporta 3.1.1 nativamente, 5.0 requiere fork/modificación
- MQTT 5.0: properties, reason codes, shared subscriptions, topic alias, flow control
- Brokers modernos (EMQX, Mosquitto 2.x, HiveMQ) soportan 5.0
- Legacy brokers solo 3.1.1

**Opciones:**
1. **3.1.1 por defecto:** Compatibilidad máxima, PubSubClient sin mods
2. **5.0 por defecto:** Features modernos, requiere lib custom o AsyncMqttClient
3. **Configurable:** `BASE_MQTT_VERSION=3/5` en config_master.h

**Decisión:** *Pendiente — evaluar AsyncMqttClient vs PubSubClient fork*

---

### D-0006: WebSocket: binary vs text para medidas
**Estado:** 🟡 Abierta
**Fecha:** 2026-12-13
**Fase:** 4 (Web/API)

**Contexto:**
- Text (JSON): legible, debug fácil, overhead ~30-50%, parsing CPU
- Binary (CBOR/MessagePack/Protobuf): compacto, rápido, requiere decoder en cliente
- Web dashboard usa JS → JSON nativo
- Apps móviles/nativas pueden usar binary

**Opciones:**
1. **Solo JSON text:** Simple, universal, acceptable overhead en LAN
2. **Dual:** `Accept: application/json` vs `Accept: application/cbor` → negociación
3. **Binary por defecto:** Eficiencia máxima, dashboard usa fallback JSON

**Decisión:** *Pendiente — prototipar ambos y medir CPU/heap en ESP32*

---

### D-0007: Board por defecto: esp32doit-devkit-v1
**Estado:** ✅ Decidida
**Fecha:** 2026-12-13
**Fase:** 1 (Infra Base)

**Contexto:**
- Board común, barata, 4MB flash, dual core, pines estándar
- Compatible con LAN8720A (RMII) nativo y W5500 SPI
- Amplia documentación community

**Decisión:** `esp32doit-devkit-v1` como `default_envs` en platformio.ini

**Consecuencias:**
- Baseline para testing CI/CD
- Pinout de referencia en HwProfile.hpp y config_master.h

---

### D-0008: Ethernet PHY por defecto: LAN8720A nativa
**Estado:** ✅ Decidida
**Fecha:** 2026-12-13
**Fase:** 1 (Infra Base)

**Contexto:**
- ESP32 clásico tiene EMAC nativo → LAN8720A RMII (0 BOM extra PHY)
- W5500 SPI funciona en TODOS los chips (S2, S3, C3, C6, H2, P4)
- LAN8720A solo en clásico

**Decisión:** `BASE_ETH_PHY_NATIVE=1` (LAN8720A) por defecto en boards clásico; W5500 en resto

**Consecuencias:**
- board_config.h detecta chip y setea `BASE_NATIVE_ETH` automáticamente
- Proyectos derivados pueden forzar `-D BASE_ETH_PHY_W5500=1`

---

### D-0009: Features core ON / sensores OFF por defecto
**Estado:** ✅ Decidida
**Fecha:** 2026-12-13
**Fase:** 1 (Infra Base)

**Contexto:**
- "Todo incluido" controlado por flags (Sección 5.1 REGLAS-MAESTRO)
- Core: Web, WiFi, Ethernet, MQTT, OTA_SIGNED, RBAC → ON
- Sensores/buses industriales → OFF (proyecto derivado los activa)

**Decisión:** `platformio.ini` common_build_flags con core ON, sensores OFF

**Consecuencias:**
- Firmware base ~200-300KB (sin drivers sensores)
- Proyecto derivado habilita solo lo que usa via `build_flags`

---

### D-0010: PINS_FROM_FILE=0 (web-configurable) por defecto
**Estado:** ✅ Decidida
**Fecha:** 2026-12-13
**Fase:** 1 (Infra Base)

**Contexto:**
- `PINS_FROM_FILE=1` = PCB producción, pines fijos, web config oculta
- `PINS_FROM_FILE=0` = Desarrollo/prototipo, pines configurables por web
- Base es librería para desarrollo → configurable

**Decisión:** Default `0` en config_master.h y HwProfile.hpp

**Consecuencias:**
- Dashboard muestra páginas de configuración de pines
- Proyecto derivado en producción cambia a `1` en su config_master.h

---

### D-0011: Idioma obligatorio: Español
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 1.1: "Todas las interacciones, explicaciones, comentarios en el código, commits y documentación deben realizarse estrictamente en español."

**Decisión:** Español obligatorio en: código (comentarios, Doxygen), docs, CHANGELOG, commits (body), issues, PRs

**Excepción:** Commit *subject* (tipo: descripción) en inglés per Conventional Commits; mensajes de release GitHub en español.

---

### D-0012: Versionado: SemVer + Conventional Commits
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 2: Versionado Semántico obligatorio
- Commits en inglés (Conventional Commits) para tooling automático

**Decisión:**
- `include/core/Version.hpp` = única fuente verdad
- `platformio.ini` inyecta `-D BASE_FW_VERSION`
- Commits: `feat:`, `fix:`, `docs:`, etc. en inglés
- Tags: `vX.Y.Z` anotados
- CHANGELOG: Keep a Changelog format

---

### D-0013: Separación include/ vs src/ (1 clase/archivo)
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 7.1: "Una clase por archivo", `.hpp` en `include/`, `.cpp` en `src/`
- Separar dominios: network/, web/, sensors/, publishers/, storage/, alarms/, modules/

**Decisión:** Estructura actual del repo ya sigue esto; mantener y enforzar en nuevos módulos.

---

### D-0014: Feature flags BASE_USE_* para todo
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 5.1: "El firmware nunca debe estar recortado de origen. Debe incluir todas las funcionalidades posibles controladas mediante directivas de preprocesador"

**Decisión:** Todo feature (sensor, bus, protocolo, expansor) tiene `BASE_USE_*` flag en config_master.h / platformio.ini / HwProfile.hpp

---

### D-0015: config_master.h como punto único configuración
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 5.2: "El usuario NO debe buscar archivo por archivo para cambiar pines, direcciones I2C, expansores, activar/desactivar funciones"
- Validaciones `#error` en tiempo de compilación obligatorias

**Decisión:** `include/config_master.h` (copiado de template) = punto único con validaciones compile-time

---

### D-0016: Secrets en secrets.h + .gitignore
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 4.1: "NUNCA hardcodeadas" credenciales, tokens, claves, certs
- Plantilla pública `secrets.h.example` SÍ se sube

**Decisión:**
- `include/secrets.h` → `.gitignore`, `.cursorignore`, `.aiignore`
- `include/secrets.h.example` → repo con valores ficticios
- `.env` / `.env.local` → desarrollo local, gitignored

---

### D-0017: OTA firmado obligatorio (SHA-256 + ECDSA)
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 6.2: "Integridad SHA-256 obligatoria + Firma ECDSA/P-256 obligatoria"

**Decisión:** Todo OTA requiere header `X-SHA256` + `X-Signature` (ECDSA/P-256 ASN.1 DER), clave pública en `secrets.h` (`OTA_PUB_KEY`)

---

### D-0018: Dual partition OTA con rollback automático
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 6.2: "Particiones duales OTA + Rollback automático (3 fallos boot → revierte)"

**Decisión:** Partition table con `factory` + `ota_0` + `ota_1`; HealthMonitor vigila primer arranque; 3 fallos → rollback automático

---

### D-0019: RBAC 4 roles
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 6.2 / RBAC_SPEC_BASE.md

**Decisión:** 4 roles jerárquicos:
1. `viewer` — Solo lectura (dashboard, status, sensores)
2. `operator` — Lectura + control actuadores, reiniciar sensores
3. `admin` — Todo + configuración, OTA, usuarios, certs
4. `central_server` — Machine-to-machine, API keys, ingest, OTA push

---

### D-0020: Mesh ESP-NOW master/slave architecture
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 8 (Buses/Mesh)

**Contexto:**
- REGLAS-MAESTRO Sección 11: Mesh ESP-NOW

**Decisión:**
- **Maestro:** ESP32 clásico/S3 con Web + Ethernet activos, coordina esclavos
- **Esclavos:** C3/S2/S3 (single core, bajo consumo), Web/Ethernet OFF, solo sensores + ESP-NOW
- **Offload:** Esclavos publican → Maestro → Servidor Central

---

### D-0021: Domain hooks (coreHooks) para extensibilidad
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 12: "El proyecto derivado implementa SOLO lo específico"

**Decisión:** 14 hooks en `include/base/core_hooks.h` (createSensor, registerDefaultSensors, sensorsJson, etc.) — proyecto derivado implementa en `SemaGlue.cpp`

---

### D-0022: Dark OLED-first design system
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 1.3 / DESIGN_SYSTEM.md
- Hardware típico: displays OLED, bajo consumo, contraste alto

**Decisión:** Paleta dark `#0b0e14` por defecto; light opcional via localStorage; teal `#06b6d4` acento

---

### D-0023: PROGMEM only para assets web
**Estado:** ✅ Decidida
**Fecha:** 2026-12-12
**Fase:** 1 (Infra Base)

**Contexto:**
- REGLAS-MAESTRO Sección 7.2 / UI_GUIDELINES.md Sección 11
- ESP32 RAM limitada (~300KB usable), heap zero para assets estáticos

**Decisión:** HTML/CSS/JS minificados + gzip en PROGMEM; `Content-Encoding: gzip` header; dashboard < 80KB gzipped

---

### D-0024: documentación pública centralizada en Docs
**Estado:** ✅ Decidida
**Fecha:** 2026-12-13
**Fase:** 1 (Infra Base)

**Contexto:**
- Base necesita documentación de integración sin afirmar que contiene un sitio MkDocs propio

**Decisión:** este repositorio conserva guías Markdown; el sitio Material/i18n y sus assets viven en el repositorio Docs

---

### D-0025: PlatformIO environments pertenecen al consumidor
**Estado:** ✅ Decidida
**Fecha:** 2026-12-13
**Fase:** 1 (Infra Base)

**Contexto:**
- Compatibilidad con varias familias ESP32 sin imponer una board a los consumidores

**Decisión:** Base se empaqueta como librería mediante `library.json`; cada firmware define su propio `platformio.ini`, environments, identidad y pines

---

### D-0026: headers de identidad pertenecen al consumidor
**Estado:** ✅ Decidida
**Fecha:** 2026-12-15
**Fase:** 1 (Infra Base)

**Contexto:**
- Las copias Base de `core/Version.hpp`, `hw/HwProfile.hpp` y `config_master.h` colisionaban con los headers del firmware
- Los selectores PHY por presencia activaban LAN8720A incluso cuando se definía solo W5500

**Decisión:** desde 0.14.1 Base elimina esos tres headers, declara su versión solo en `library.json`, restaura `EthernetManager.cpp` con macros `BASE_*` y usa selectores PHY numéricos mutuamente excluyentes

---

## Plantilla para Nuevas ADRs

```markdown
### D-XXXX: Título breve
**Estado:** 🟡 Abierta | ✅ Decidida | ❌ Rechazada | 🔄 Revisada
**Fecha:** YYYY-MM-DD
**Fase:** N (nombre)

**Contexto:**
- Descripción del problema/necesidad
- Restricciones técnicas/negocio
- Alternativas consideradas

**Decisión:**
- Opción elegida y justificación

**Consecuencias:**
- Positivas (+)
- Negativas (-)
- Riesgos/mitigaciones

**Referencias:**
- Issues, PRs, docs, specs relacionados
```

---

## Estado Global

| Categoría | Total | Abiertas | Decididas | Rechazadas |
|-----------|-------|----------|-----------|------------|
| Arquitectura | 8 | 2 | 6 | 0 |
| Seguridad | 3 | 0 | 3 | 0 |
| Configuración | 4 | 0 | 4 | 0 |
| UI/UX | 2 | 0 | 2 | 0 |
| Testing/CI | 1 | 0 | 1 | 0 |
| **TOTAL** | **18** | **2** | **16** | **0** |

---

**FIN — Registrar toda decisión técnica no trivial como ADR.**