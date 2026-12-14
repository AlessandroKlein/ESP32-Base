# RBAC SPEC BASE — Control de Acceso Basado en Roles ESP32-Base

> **Versión:** 1.0 | **Fecha:** 2026-12-12 | **Estado:** Base para proyectos derivados
> **Origen:** ESP32-Base `docs/Seguridad.md`

---

## 1. Modelo de Roles

| Rol | Permisos | Uso Típico |
|-----|----------|------------|
| `viewer` | Solo **GET** `/api/v1/*` | Monitoreo, dashboards públicos |
| `operator` | GET + POST/PUT config **no crítica** | Operación diaria, ajustes sensores |
| `admin` | **Acceso completo** (OTA, restart, security, GPIO) | Administración del dispositivo |
| `central_server` | Acceso completo + **comandos OTA** + config remota | Servidor Central (Webs) |

---

## 2. Configuración (JSON en `security.roles`)

```json
{
  "clave-api-admin": "admin",
  "clave-operador-1": "operator",
  "clave-monitoreo": "viewer",
  "server-key-central": "central_server",
  "clave-extra-1": "operator"
}
```

- **Clave** = `api_key` / `server_key` / `extra_keys[]` configurada en el dispositivo
- **Valor** = rol asignado
- **Hot reload:** Cambios aplicados sin reiniciar

---

## 3. Matriz de Permisos por Endpoint

| Endpoint | viewer | operator | admin | central_server |
|----------|--------|----------|-------|----------------|
| `GET /api/v1/status` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/health` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/config` | ✅ | ✅ | ✅ | ✅ |
| `PUT /api/v1/config` | ❌ | ✅* | ✅ | ✅ |
| `POST /api/v1/config/network` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/config/system` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/config/sensors` | ❌ | ✅ | ✅ | ✅ |
| `POST /api/v1/config/io` | ❌ | ✅ | ✅ | ✅ |
| `POST /api/v1/config/buses` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/security/keys` | ❌ | ❌ | ✅ | ❌ |
| `POST /api/v1/restart` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/ota` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/ota/rollback` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/ota/check` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/ota/download` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/gpio` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/gpio` (write) | ❌ | ❌ | ✅ | ✅ |
| `GET /api/v1/backup` | ❌ | ❌ | ✅ | ✅ |
| `POST /api/v1/backup` | ❌ | ❌ | ✅ | ✅ |
| `GET /api/v1/update/check` | ❌ | ✅ | ✅ | ✅ |
| `GET /api/v1/capabilities` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/sensors` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/history` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/events` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/alarms` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/forecast` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/network` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/energy` | ✅ | ✅ | ✅ | ✅ |
| `GET /api/v1/diagnostics` | ✅ | ✅ | ✅ | ✅ |

* `operator` puede PUT config general pero **NO** network/system/security

---

## 4. Implementación en HttpServer

```cpp
// Middleware de autenticación
enum class AuthLevel { None, Viewer, Operator, Admin, CentralServer };

AuthLevel getAuthLevel(const String& apiKey) {
    if (apiKey == config.apiKey) return AuthLevel::Admin;  // api_key = admin por defecto
    if (apiKey == config.serverKey) return AuthLevel::CentralServer;
    for (auto& [key, role] : config.extraKeys) {
        if (key == apiKey) {
            if (role == "viewer") return AuthLevel::Viewer;
            if (role == "operator") return AuthLevel::Operator;
            if (role == "admin") return AuthLevel::Admin;
            if (role == "central_server") return AuthLevel::CentralServer;
        }
    }
    return AuthLevel::None;
}

// Decorador de endpoints
#define REQUIRE_AUTH(level) \
    do { \
        AuthLevel auth = getAuthLevel(request.header("X-API-Key")); \
        if (auth < level) { \
            return reply.code(403).send({{"error", "Permisos insuficientes"}}); \
        } \
    } while(0)

// Uso en handlers
server.on("/api/v1/config", HTTP_PUT, [](Request& req, Response& res) {
    REQUIRE_AUTH(AuthLevel::Operator);  // operator o superior
    // ...
});

server.on("/api/v1/ota", HTTP_POST, [](Request& req, Response& res) {
    REQUIRE_AUTH(AuthLevel::Admin);  // admin o central_server
    // ...
});
```

---

## 5. Configuración de Claves

### 5.1 `api_key` (Admin por defecto)
```json
// config.json
{
  "security": {
    "apiKey": "clave-admin-super-secreta",
    "serverKey": "clave-servidor-central",
    "extraKeys": {
      "operador-planta": "operator",
      "monitoreo-sala": "viewer",
      "script-automatizacion": "operator"
    }
  }
}
```

### 5.2 Gestión via API
```bash
# Listar claves (admin)
GET /api/v1/security/keys  (X-API-Key: admin)

# Añadir clave (admin)
POST /api/v1/security/keys
{"key": "nueva-clave", "role": "operator"}

# Revocar clave (admin)
DELETE /api/v1/security/keys
{"key": "clave-a-revocar"}
```

---

## 6. Rate Limiting (Por Rol)

| Rol | Requests/min | Burst |
|-----|--------------|-------|
| `viewer` | 30 | 10 |
| `operator` | 60 | 20 |
| `admin` | 120 | 50 |
| `central_server` | 300 | 100 |

```cpp
// Implementación simple (token bucket por IP+rol)
struct RateLimiter {
    std::map<String, TokenBucket> buckets;
    bool allow(const String& key, AuthLevel role) {
        auto& bucket = buckets[key];
        int rate = (role == AuthLevel::CentralServer) ? 300 :
                   (role == AuthLevel::Admin) ? 120 :
                   (role == AuthLevel::Operator) ? 60 : 30;
        return bucket.consume(rate / 60.0);
    }
};
```

---

## 7. Sanitización de Entradas

```cpp
// Todas las entradas JSON validadas
bool validateConfigPut(const JsonDocument& doc) {
    // Schema validation (ArduinoJson)
    if (!doc.containsKey("wifi") && !doc.containsKey("sensors") && ...) return false;
    
    // Sanitizar strings (longitud, caracteres)
    auto sanitize = [](const String& s) -> String {
        String out = s;
        out.replace("<", "&lt;").replace(">", "&gt;");
        out.replace("\"", "&quot;").replace("'", "&#x27;");
        if (out.length() > 256) out = out.substring(0, 256);
        return out;
    };
    
    // Validar tipos esperados
    if (doc["wifi"]["ssid"].is<String>() && doc["wifi"]["ssid"].as<String>().length() > 32) return false;
    if (doc["sensors"].is<JsonArray>()) {
        for (auto& s : doc["sensors"].as<JsonArray>()) {
            if (!s["id"].is<String>() || !s["model"].is<String>()) return false;
        }
    }
    return true;
}
```

---

## 8. Auditoría de Accesos

```cpp
// Log de accesos sensibles (LittleFS /api/v1/events)
void auditLog(AuthLevel auth, const String& endpoint, bool allowed) {
    if (auth >= AuthLevel::Operator || !allowed) {
        EventLog::add({
            .kind = "audit",
            .source = "auth",
            .message = allowed ? "ACCESS GRANTED" : "ACCESS DENIED",
            .metadata = {
                {"endpoint", endpoint},
                {"role", roleName(auth)},
                {"ip", clientIP()}
            }
        });
    }
}
```

---

## 9. Uso en Proyectos Derivados

```bash
# 1. Copiar base
cp ESP32-Base/docs/RBAC_SPEC_BASE.md docs/RBAC_SPEC.md

# 2. Adaptar matriz de permisos si tu proyecto tiene endpoints extra
# 3. Definir roles adicionales si necesitas granularidad distinta
# 4. Configurar claves por defecto en secrets.h.example
```

```cpp
// En tu main.cpp o ConfigManager::defaults()
config.security.apiKey = BASE_API_KEY;      // admin
config.security.serverKey = BASE_SERVER_KEY; // central_server
config.security.extraKeys = {
    {"operator-key", "operator"},
    {"viewer-key", "viewer"}
};
```

---

## 10. Checklist de Seguridad

- [ ] `api_key` por defecto **cambiada** en producción
- [ ] `server_key` **distinta** de `api_key`
- [ ] `extra_keys` con roles mínimos necesarios
- [ ] Rate limiting activo en todos los endpoints
- [ ] Sanitización en todos los PUT/POST
- [ ] Auditoría de accesos denegados
- [ ] OTA firmado (ECDSA) + SHA-256 obligatorio
- [ ] mTLS configurado en entornos enterprise
- [ ] `.gitignore` incluye `secrets.h`, `.env`, `*.pem`

---

**FIN — Especificación RBAC completa. Copiar a `docs/RBAC_SPEC.md` en tu proyecto.**