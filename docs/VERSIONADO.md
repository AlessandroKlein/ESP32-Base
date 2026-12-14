# VERSIONADO — SemVer, Convenciones Commit y Release Flow

> **Versión:** 1.0 | **Fecha:** 2026-12-13 | **Estado:** Vigente
> **Origen:** REGLAS-MAESTRO-DESARROLLO.md Sección 2

---

## 1. Versionado Semántico (SemVer)

**Formato:** `vMAJOR.MINOR.PATCH`

| Componente | Cuándo incrementar | Ejemplo |
|------------|-------------------|---------|
| **MAJOR** | Breaking changes en API pública, protocolo, formato almacenamiento, interfaz hardware | `v1.0.0` → `v2.0.0` |
| **MINOR** | Nuevas funcionalidades compatibles hacia atrás, nuevos endpoints, nuevos sensores | `v1.0.0` → `v1.1.0` |
| **PATCH** | Bugfixes, mejoras internas, docs, refactors sin cambio de comportamiento | `v1.0.0` → `v1.0.1` |

### 1.1 Pre-releases
| Sufijo | Uso |
|--------|-----|
| `-alpha.N` | Desarrollo temprano, inestable |
| `-beta.N` | Feature-complete, testing |
| `-rc.N` | Release candidate, candidato a producción |

### 1.2 Versión Actual
**v0.13.0** — Infraestructura base completada (patch: completar archivos obligatorios)

---

## 2. Fuente de Verdad de Versión

| Archivo | Qué define | Quién lo usa |
|---------|------------|--------------|
| `include/core/Version.hpp` | `BASE_FW_VERSION`, `BASE_HW_VERSION`, `BASE_CONFIG_SCHEMA_VERSION`, `BASE_PROTOCOL_VERSION` | **ÚNICA FUENTE** — Todo el código |
| `platformio.ini` | `-D BASE_FW_VERSION="X.Y.Z"` inyectado al build | Build system |
| `firmware_manifest.json` | `version`, `sha256`, `board_id`, `hw_version` | OTA / GitHub Release |
| `CHANGELOG.md` | Historial legible por humanos | Desarrolladores / Usuarios |
| `library.json` | `version` para PlatformIO Registry | Package manager |

> **Regla:** `Version.hpp` es la **única fuente de verdad**. `platformio.ini` la inyecta al compilar. Nunca duplicar ni divergir.

---

## 3. Convenciones de Commit (Conventional Commits)

**Formato:** `<tipo>[scope opcional]: <descripción corta>`

### 3.1 Tipos Permitidos

| Tipo | Descripción | Versión |
|------|-------------|---------|
| `feat` | Nueva funcionalidad | MINOR |
| `fix` | Corrección de bug | PATCH |
| `docs` | Solo documentación | PATCH (o none) |
| `refactor` | Refactor sin cambio de comportamiento | PATCH |
| `test` | Tests nuevos o modificados | PATCH |
| `chore` | Mantenimiento, deps, build, CI | PATCH (o none) |
| `build` | Sistema de build, deps externas | PATCH |
| `ci` | CI/CD pipelines | PATCH |
| `perf` | Mejora de performance | PATCH |
| `security` | Fix de seguridad | PATCH (o MINOR/MAJOR) |
| `breaking` | **BREAKING CHANGE** (en body o `!`) | MAJOR |

### 3.2 Ejemplos

```bash
# Feature nueva
git commit -m "feat(web): add sensor calibration endpoint
- POST /api/v1/sensors/:id/calibrate
- Validación JSON schema
- Persistencia en NVS"

# Bugfix
git commit -m "fix(mqtt): reconnect backoff respects max_interval
- Clamp exponential backoff to MQTT_MAX_RECONNECT_MS
- Fixes #42"

# Breaking change
git commit -m "breaking(api): rename /api/v1/status to /api/v1/system/status
- All clients must update
- Old endpoint returns 410 Gone"

# Docs only
git commit -m "docs: update GUIA.md with ESP32-S3 setup"

# Chore
git commit -m "chore(deps): update ArduinoJson to 6.21.5"
```

### 3.3 Reglas
- **Descripción corta:** ≤ 72 chars, imperativo, minúscula inicial
- **Idioma:** Inglés obligatorio en commits (estándar internacional)
- **Body opcional:** Detalles, motivación, breaking changes, issue refs
- **Un commit = una unidad lógica** (no mezclar feat + fix + docs)

---

## 4. Flujo de Release

### 4.1 Preparación
```bash
# 1. Verificar estado limpio
git status

# 2. Ejecutar checklist pre-entrega (15 items)
./scripts/pre_delivery_check.sh

# 3. Actualizar CHANGELOG.md (ver sección 5)

# 4. Bump versión en include/core/Version.hpp
#    Editar BASE_FW_VERSION = "X.Y.Z"
```

### 4.2 Tag y Push
```bash
# 1. Commit final con bump de versión
git add include/core/Version.hpp CHANGELOG.md
git commit -m "chore(release): vX.Y.Z"

# 2. Tag anotado
git tag -a vX.Y.Z -m "vX.Y.Z: descripción breve del release"

# 3. Push con tags
git push origin main --tags
```

### 4.3 GitHub Release
```bash
# Generar firmware.bin primero
pio run -e esp32doit-devkit-v1

# Crear release con notas y binario
gh release create vX.Y.Z --repo AlessandroKlein/ESP32-Base \
  --title "vX.Y.Z - $(date +%Y-%m-%d)" \
  --notes-file <(cat <<'EOF'
## vX.Y.Z - 2026-12-13
### Added
- Nueva funcionalidad X
- Soporte para sensor Y

### Changed
- Comportamiento modificado Z

### Fixed
- Bug corregido W

### Security
- Vulnerabilidad corregida V
EOF
) .pio/build/esp32doit-devkit-v1/firmware.bin
```

### 4.4 Firmware Manifest
Actualizar `firmware_manifest.json` con SHA-256 del binario:
```bash
# Generar SHA-256
sha256sum .pio/build/esp32doit-devkit-v1/firmware.bin

# Actualizar firmware_manifest.json
# {
#   "version": "X.Y.Z",
#   "sha256": "...",
#   "board_id": "esp32doit-devkit-v1",
#   "hw_version": "rev0",
#   "build_date": "2026-12-13T...",
#   "git_commit": "..."
# }
```

### 4.5 Deploy Docs
Automático via GitHub Actions al push a `main` con tag. Verificar:
```bash
gh run list --limit 1
```

---

## 5. CHANGELOG.md — Keep a Changelog

### 5.1 Formato
```markdown
# Changelog

All notable changes to this project will be documented in this format.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [v0.13.0] - 2026-12-13
### Added
- `include/core/Version.hpp` — Single source of truth for version
- `include/hw/HwProfile.hpp` — Hardware profile with board identity
- `platformio.ini` — Complete build config for 10+ ESP32 boards
- `include/config_master.h` — Validated hardware configuration
- `include/secrets.h` — Secrets template (gitignored)
- `docs/DESIGN_SYSTEM.md`, `ARCHITECTURE.md`, `UI_GUIDELINES.md` — Base docs
- `docs/REGLAS-DE-TRABAJO.md` — Development workflow
- `docs/VERSIONADO.md` — Versioning policy
- `docs/CHANGELOG.md` — This file
- `docs/MEJORAS.md` — Roadmap 9 phases
- `mkdocs.yml` — Documentation navigation
- `firmware_manifest.json` — OTA manifest template

### Changed
- N/A (initial infrastructure completion)

### Fixed
- N/A

### Security
- `secrets.h` added to .gitignore

## [v0.12.0] - 2026-12-12
### Added
- Initial ESP32-Base library release
- Core modules: SemaCore, ModuleRegistry, ConfigManager, EventBus, Scheduler
- Network: WiFiManager, EthernetManager, MQTT
- Web: HttpServer with REST API, WebSocket, OTA, Auth
- Storage: NvsStore, HistoryStore
- Sensors: SensorManager with factory pattern
- Publishers: HTTP, MQTT, Weather services (Store&Forward)
- Alarms: RuleEngine, EventLog
- Industrial: CAN, Modbus, LoRa, Zigbee, BACnet
- Mesh: ESP-NOW master/slave
```

### 5.2 Secciones Obligatorias
| Sección | Cuándo usar |
|---------|-------------|
| `### Added` | Nueva funcionalidad |
| `### Changed` | Cambio en comportamiento existente |
| `### Deprecated` | Funcionalidad marcada para eliminación |
| `### Removed` | Funcionalidad eliminada |
| `### Fixed` | Bugfix |
| `### Security` | Fix de seguridad |

### 5.3 Reglas
- **Una entrada por versión** (no duplicar)
- **Orden cronológico inverso** (más reciente arriba)
- **Links a issues/PRs** cuando aplique: `Fixes #123`
- **Fecha ISO** en encabezado: `## [vX.Y.Z] - YYYY-MM-DD`

---

## 6. Versionado de Componentes Internos

| Componente | Macro | Qué cambia |
|------------|-------|------------|
| Firmware | `BASE_FW_VERSION` | SemVer completo |
| Hardware/PCB | `BASE_HW_VERSION` | `rev0`, `rev1`, `v1.0`, `v1.1`... |
| Config Schema | `BASE_CONFIG_SCHEMA_VERSION` | Entero incremental (migración NVS/LittleFS) |
| Protocolo API/MQTT/OTA | `BASE_PROTOCOL_VERSION` | Entero incremental (compatibilidad cliente-servidor) |

> **Regla:** Cambiar `BASE_CONFIG_SCHEMA_VERSION` obliga a migración de config. Cambiar `BASE_PROTOCOL_VERSION` rompe compatibilidad con servidor central.

---

## 7. PlatformIO Library Version

`library.json` debe sincronizarse con `BASE_FW_VERSION` al publicar:
```json
{
  "version": "0.13.0"
}
```
Publicar: `pio package publish`

---

## 8. Referencias

- [SemVer 2.0.0](https://semver.org/)
- [Keep a Changelog](https://keepachangelog.com/)
- [Conventional Commits](https://www.conventionalcommits.org/)
- `REGLAS-DE-TRABAJO.md` — Flujo de desarrollo y DoD
- `CONTINUACION.md` — Estado actual + próximos pasos

---

**FIN — Política de versionado de cumplimiento obligatorio.**