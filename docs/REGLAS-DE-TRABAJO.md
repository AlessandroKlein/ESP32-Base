# REGLAS DE TRABAJO — Flujo de Desarrollo, Versionado y DoD

> **Versión:** 1.0 | **Fecha:** 2026-12-13 | **Estado:** Vigente
> **Origen:** REGLAS-MAESTRO-DESARROLLO.md Sección 11

---

## 1. Flujo de Trabajo Estándar

### 1.1 Rama de Desarrollo
```bash
# 1. Crear rama feature desde main
git checkout -b feat/nueva-funcionalidad

# 2. Desarrollar con:
#    - Flags BASE_USE_* en config_master.h / platformio.ini
#    - Código en include/core/ + src/core/ (una clase por archivo)
#    - Tests en test/
#    - Documentación inline (Doxygen)

# 3. Validar localmente ANTES de commit
pio run -e esp32doit-devkit-v1      # Compilar
pio test                             # Tests
python -m mkdocs build               # Docs (si aplica)
python scripts/validate_config_master.py include/config_master.h  # Validar pines
```

### 1.2 Actualizar Memoria del Proyecto (Obligatorio antes de commit)
- `CHANGELOG.md` — Nueva entrada (Keep a Changelog)
- `MEJORAS.md` — Si cambia estado de fases/DoD
- `mkdocs.yml` — Si hay nuevos archivos `.md`
- `VERSIONADO.md` — Si cambia política de versionado
- `CONTINUACION.md` — Estado actual + próximos pasos
- `PENDIENTES.md` — Backlog actualizado

### 1.3 Bump de Versión
Editar `include/core/Version.hpp` (SemVer):
- **MAJOR:** Breaking changes en API pública / protocolo / almacenamiento
- **MINOR:** Nuevas funcionalidades compatibles hacia atrás
- **PATCH:** Bugfixes, mejoras internas, docs

### 1.4 Commit Convencional (Inglés Obligatorio)
```bash
git add -A
git commit -m "feat: descripción corta
- Detalle 1
- Detalle 2"
```

**Tipos:** `feat`, `fix`, `docs`, `refactor`, `test`, `chore`, `build`, `ci`, `perf`, `security`

### 1.5 Tag + Push + Release GitHub
```bash
git tag -a vX.Y.Z -m "vX.Y.Z: descripción"
git push origin main --tags

gh release create vX.Y.Z --repo AlessandroKlein/ESP32-Base \
  --notes-file <(cat <<'EOF'
## vX.Y.Z - Fecha
### Added
- ...
### Changed
- ...
### Fixed
- ...
EOF
) firmware.bin
```

### 1.6 Deploy Docs
Automático via GitHub Actions al push a `main`. Verificar:
```bash
gh run list --limit 1
```

---

## 2. Definition of Done (DoD)

**Ninguna tarea se considera completa hasta que TODOS los items pasen:**

| # | Verificación | Comando / Acción |
|---|--------------|------------------|
| 1 | Código en **español** + Doxygen | Revisión manual |
| 2 | Compatibilidad **multi-chip ESP32** (Xtensa/RISC-V) | `pio run -e esp32doit-devkit-v1 -e esp32-s3-devkitc-1 -e esp32-c3-devkitm-1` |
| 3 | Pines/flags **centralizados** (`config_master.h`, `HwProfile.hpp`, `platformio.ini`) | Revisión manual |
| 4 | Bloqueo páginas pines si `BASE_PINS_FROM_FILE=1` | Test manual web UI |
| 5 | Secretos **fuera del repo** (`.gitignore` + `secrets.h`) | `git status` |
| 6 | **Versión bump** + `CHANGELOG.md` | `cat include/core/Version.hpp && head -30 CHANGELOG.md` |
| 7 | **Compila sin warnings** en todos los envs | `pio run -e esp32doit-devkit-v1 2>&1 | grep -i warning` |
| 8 | **mkdocs build** sin errores | `python -m mkdocs build 2>&1 | tail -20` |
| 9 | `CHANGELOG.md` formato **Keep a Changelog** | Revisión manual |
| 10 | `MEJORAS.md` refleja estado real | Revisión manual |
| 11 | `mkdocs.yml` navegación actualizada | `grep -A2 "nav:" mkdocs.yml` |
| 12 | Tests pasan | `pio test` |
| 13 | Endpoints críticos: auth + rate limit + sanitización | Revisión código |
| 14 | OTA: SHA-256 + ECDSA + rollback auto | Revisión código |
| 15 | Validación `#error` en pines/I2C compile-time | `python scripts/validate_config_master.py include/config_master.h` |

---

## 3. Checklist Pre-Entrega (Automática)

Ejecutar antes de **CADA** respuesta con código:

```bash
# Script rápido de verificación
./scripts/pre_delivery_check.sh
```

Contenido sugerido `scripts/pre_delivery_check.sh`:
```bash
#!/bin/bash
set -e
echo "=== PRE-ENTREGA CHECK ==="
echo "1. Version: $(cat include/core/Version.hpp | grep BASE_FW_VERSION)"
echo "2. Compilando esp32doit-devkit-v1..."
pio run -e esp32doit-devkit-v1 >/dev/null && echo "   ✓ OK" || echo "   ✗ FAIL"
echo "3. Validando config_master.h..."
python scripts/validate_config_master.py include/config_master.h && echo "   ✓ OK" || echo "   ✗ FAIL"
echo "4. mkdocs build..."
python -m mkdocs build >/dev/null && echo "   ✓ OK" || echo "   ✗ FAIL"
echo "5. Git status (secrets.h no tracked)..."
git status --porcelain | grep -v "^??" | grep -v "secrets.h" && echo "   ✗ UNTRACKED CHANGES" || echo "   ✓ CLEAN"
echo "=== FIN ==="
```

---

## 4. Reglas de Código

| Regla | Descripción |
|-------|-------------|
| **Una clase por archivo** | `.hpp` en `include/`, `.cpp` en `src/` |
| **Separar dominios** | `core/network/`, `core/web/`, `core/sensors/`, `core/publishers/`, `core/storage/`, `core/alarms/`, `core/modules/` |
| **No mezclar responsabilidades** | WiFi ≠ Web, Sensores ≠ Publicadores |
| **Comentar el "por qué"** | No el "qué"; `// TODO:` / `// FIXME:` con fecha y autor |
| **Feature flags obligatorios** | Todo feature con `BASE_USE_*=0/1` compilación condicional |
| **Sin código muerto** | Eliminar, no comentar |
| **Assets web en PROGMEM** | Zero heap en runtime |
| **LittleFS para config > 4 KB** | NVS solo claves pequeñas |
| **Buffer pooling / zero-copy** | En HTTP paths críticos |
| **`const` correctness** | En getters y parámetros de entrada |

---

## 5. No Inventar / No Refactorizar Sin Plan

- **Verificar contra código real** o documentación oficial (PlatformIO, ESP-IDF, arduino-esp32)
- **Ante la duda: preguntar**, no asumir
- **No refactorizar código que no se toca** — solo cleanup local < 10 líneas en archivos modificados
- **Cambios estructurales** → issue + plan separado

---

## 6. Arquitectura de Módulos (Patrón Obligatorio)

### 6.1 Interface Estándar `IModule`
```cpp
// include/core/IModule.hpp
class IModule {
public:
    virtual ~IModule() = default;
    virtual bool init() = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual void deinit() = 0;
    virtual const char* name() const = 0;
    virtual uint8_t priority() const = 0;  // orden de inicio
};
```

### 6.2 Ciclo de Vida Requerido
| Fase | Método | Responsabilidad |
|------|--------|-----------------|
| Inicialización | `init()` | Detectar hardware, registrar en factory, validar config |
| Arranque | `start()` | Iniciar tareas periódicas, timers, conexiones |
| Parada | `stop()` | Pausar tareas, cancelar timers, flush colas |
| Limpieza | `deinit()` | Liberar drivers, memoria, buffers, colas |

### 6.3 Módulos Base (Referencia)
- `SensorModule` — Sensores I²C/1-Wire/ADC/UART/SPI/PCNT
- `PublishersModule` — HTTP, MQTT, Weather services (Store&Forward)
- `AlarmModule` — RuleEngine, EventLog, WebSocket events
- `ConfigModule` — ConfigManager, NVS, LittleFS, hot reload
- `NetworkModule` — WiFiManager, EthernetManager, MQTT
- `WebModule` — HttpServer, WebSocket, Auth, OTA
- `StorageModule` — NvsStore, HistoryStore, Storage interface

---

## 7. Documentación Obligatoria

| Archivo | Cuándo actualizar |
|---------|-------------------|
| `CHANGELOG.md` | **Cada commit** que cambia comportamiento de usuario |
| `MEJORAS.md` | Cuando avanza/retrasa fase del roadmap |
| `mkdocs.yml` | Cuando se añade/elimina/renombra `.md` en `docs/` |
| `CONTINUACION.md` | Al final de cada sesión de trabajo |
| `PENDIENTES.md` | Al añadir/completar/repriorizar tareas |
| `DUDAS-Y-DECISIONES.md` | Al tomar decisión técnica no trivial (ADR) |
| `README.md` | Si cambia instalación, uso básico, badges |

---

## 8. Seguridad en Código

| Práctica | Implementación |
|----------|----------------|
| **Sanitización entradas** | `ArduinoJson` + validación schema en `/api/v1/*` |
| **Auth obligatoria** | `X-API-Key` header + session cookie en web |
| **Rate limiting** | Token bucket en endpoints escritura |
| **Validación Content-Type** | `application/json`, `multipart/form-data` |
| **Límite payload** | `server.maxRequestSize` configurable |
| **Credenciales** | Solo `secrets.h` / `.env` (en `.gitignore`) |
| **OTA firmado** | ECDSA/P-256 + SHA-256 obligatorio |
| **Rollback auto** | 3 fallos boot → revert partición anterior |

---

## 9. Testing

| Nivel | Herramienta | Cobertura Mínima |
|-------|-------------|------------------|
| **Unit** | Unity (PlatformIO) | Módulos core, parsing, validación |
| **Integración** | `pio test -e native` | ConfigManager, SensorFactory, Publisher queue |
| **Hardware** | Manual en target | WiFi, Ethernet, OTA, sensores físicos |
| **Smoke** | `pio run -e <env>` | Todos los envs definidos en `platformio.ini` |

---

## 10. Referencias

- `VERSIONADO.md` — SemVer, commits, releases
- `CONTINUACION.md` — Estado actual + próximos pasos
- `PENDIENTES.md` — Backlog priorizado
- `DUDAS-Y-DECISIONES.md` — ADR D-0001+
- `GUIA.md` — Guía de inicio rápido
- `PINES-POR-BOARD.md` — Mapeo pines por env PlatformIO

---

**FIN — Este documento es de cumplimiento obligatorio para todo el equipo.**