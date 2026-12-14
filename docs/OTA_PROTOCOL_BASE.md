# OTA PROTOCOL BASE — Protocolo de Actualización ESP32-Base

> **Versión:** 1.0 | **Fecha:** 2026-12-12 | **Estado:** Base para proyectos derivados
> **Origen:** ESP32-Base `docs/OTA-y-Actualizacion.md`

---

## 1. Principios

| Principio | Implementación |
|-----------|----------------|
| **Simplicidad física** | Botón BOOT/FLASH > 3s al arrancar = modo OTA |
| **Seguridad por capas** | SHA-256 + ECDSA/P-256 + RBAC + mTLS opcional |
| **Resiliencia** | Particiones A/B + rollback automático + health check |
| **Redes inestables** | HTTP Range Requests (descarga reanudable) |
| **Auditoría** | `firmware_manifest.json` con SHA-256 + metadatos |

---

## 2. Modos de Entrada OTA

### 2.1 Botón Físico (Arranque)
```
Mantener BOOT/FLASH pulsado > 3s durante power-on
  → Inicia WebServer AP en 192.168.4.1
  → Sirve /ota (subida multipart)
  → Sin auth (acceso físico = confianza)
```

### 2.2 Secuencia de Pulsaciones (Runtime)
```
3 pulsaciones rápidas (< 500ms cada una) en GPIO configurable
  → Inicia modo OTA WebServer AP
  → Útil si botón BOOT no accesible
```

### 2.3 Comando Remoto (API)
```
POST /api/v1/ota/check  (server_key + RBAC admin/central_server)
  → Verifica release en GitHub
POST /api/v1/ota/download  (server_key + Range requests)
  → Descarga streaming a partición ota_1
POST /api/v1/ota  (multipart, server_key + X-SHA256 + X-Signature)
  → Subida directa con verificación criptográfica
```

---

## 3. Arquitectura de Particiones

```
+------------------+ 0x00000
|   nvs (24 KB)    |
+------------------+
|  otadata (8 KB)  | ← Metadatos OTA (partición activa, contador rollback)
+------------------+
|   factory (1 MB) | ← Rescate: firmware mínimo con OTA USB/Serial
+------------------+
|    ota_0 (1.5MB) | ← App 0
+------------------+
|    ota_1 (1.5MB) | ← App 1 (destino descarga)
+------------------+
|  littlefs (rest) | ← Config, histórico, eventos
+------------------+
```

**Flash mínimo recomendado:** 4 MB (2 MB app + 1 MB factory + 1 MB FS)

---

## 4. Flujo de Actualización Segura

```mermaid
sequenceDiagram
    participant User as Usuario/Servidor
    participant Device as Dispositivo
    participant GitHub as GitHub Releases

    User->>Device: POST /api/v1/ota/check
    Device->>GitHub: GET /repos/.../releases/latest
    GitHub-->>Device: {tag, assets[], body}
    Device-->>User: {version, url, sha256, changelog}

    User->>Device: POST /api/v1/ota/download {url}
    Device->>GitHub: GET /.../firmware.bin (Range: bytes=0-)
    GitHub-->>Device: Stream chunks → partición ota_1
    Device-->>User: {progress, status}

    User->>Device: POST /api/v1/ota (multipart)
    Note right of Device: X-SHA256: <hash>\nX-Signature: <b64 ECDSA>
    Device->>Device: verifyOtaSignature(pubKey, sha256, signature)
    alt Firma válida + SHA-256 coincide
        Device->>Device: esp_ota_set_boot_partition(ota_1)
        Device->>Device: esp_restart()
    else Firma inválida
        Device-->>User: 400 {error: "Firma inválida"}
        Device->>Device: Borra partición ota_1
    end

    Note over Device: Boot en ota_1
    Device->>Device: HealthMonitor vigila 60s
    alt HEALTHY reportado
        Device->>Device: esp_ota_mark_app_valid_cancel_rollback()
    else 3 fallos / timeout
        Device->>Device: Rollback automático a ota_0
    end
```

---

## 5. Verificación Criptográfica

### 5.1 Generación de Claves (Una vez)
```bash
# Clave privada (guardar SEGURA, solo para firmar releases)
openssl ecparam -genkey -name prime256v1 -noout -out ota_key.pem

# Clave pública (incluir en firmware como OTA_PUB_KEY)
openssl ec -in ota_key.pem -pubout -out ota_pubkey.pem
```

### 5.2 Firmado de Release (CI/CD)
```bash
# SHA-256 del binario
SHA256=$(sha256sum firmware.bin | cut -d' ' -f1)

# Firma ECDSA (ASN.1 DER, base64)
SIGNATURE=$(openssl dgst -sha256 -sign ota_key.pem firmware.bin | base64 -w0)

# En GitHub Release: adjuntar firmware.bin + release_notes.md
# En firmware_manifest.json: incluir sha256
```

### 5.3 Verificación en Dispositivo (HttpServer.cpp)
```cpp
bool verifyOtaSignature(const String& otaPubKey, const uint8_t* sha256, const String& signatureB64) {
    // 1. Decode base64 signature
    // 2. Parse PEM public key (mbedtls_pk_parse_public_key)
    // 3. Verify ECDSA (mbedtls_pk_verify MBEDTLS_MD_SHA256)
    return ret == 0;
}
```

---

## 6. Endpoints OTA Estándar

| Endpoint | Método | Auth | Descripción |
|----------|--------|------|-------------|
| `/api/v1/ota/check` | POST | `server_key` | Verificar releases en GitHub |
| `/api/v1/ota/download` | POST | `server_key` | Descargar con Range/Resume |
| `/api/v1/ota/status` | GET | `api_key` | Estado particiones + progreso |
| `/api/v1/ota/rollback` | POST | `server_key` + `admin` | Rollback manual |
| `/api/v1/ota/binary` | GET | `server_key` | Binario directo (scripts) |
| `/api/v1/ota/mtls` | GET/POST | `server_key` | Configurar certs mTLS |
| `/api/v1/ota` | POST (multipart) | `server_key` + `X-SHA256` + `X-Signature` | Subida directa |

**Headers requeridos para subida:**
```
X-SHA256: <hex_sha256_32_bytes>
X-Signature: <base64_ecdsa_der>
Content-Type: multipart/form-data; boundary=----...
```

---

## 7. Rollback Automático

```cpp
// En setup() tras boot exitoso
void onBoot() {
    // Marcar app actual como válida (cancela rollback pendiente)
    esp_ota_mark_app_valid_cancel_rollback();
    
    // HealthMonitor inicia vigilia
    healthMonitor.startBootWatchdog(60000); // 60s
}

// HealthMonitor callback
void onHealthCheck(HealthStatus status) {
    if (status == HEALTHY) {
        // Confirmado estable
        healthMonitor.stopBootWatchdog();
    } else if (healthMonitor.bootFailures >= 3) {
        // Rollback automático
        esp_ota_set_boot_partition(previous_partition);
        esp_restart();
    }
}
```

---

## 8. Protección Durante Flasheo

```cpp
// Deshabilitar endpoints críticos durante OTA
if (otaState == OTA_DOWNLOADING || otaState == OTA_WRITING) {
    server.on("/api/v1/config", [](...){ send(403, "OTA in progress"); });
    server.on("/api/v1/gpio", [](...){ send(403, "OTA in progress"); });
    server.on("/api/v1/restart", [](...){ send(403, "OTA in progress"); });
}
```

---

## 9. mTLS Opcional (Enterprise)

```cpp
// Configuración via /api/v1/ota/mtls
struct MtlsConfig {
    String caCert;      // CA que firma certificado servidor
    String clientCert;  // Certificado cliente
    String clientKey;   // Clave privada cliente
    bool verifyHostname = true;
};

// Uso en HTTPClient
WiFiClientSecure client;
client.setCACert(mtls.caCert.c_str());
client.setCertificate(mtls.clientCert.c_str());
client.setPrivateKey(mtls.clientKey.c_str());
```

---

## 10. Firmware Manifest (JSON)

```json
{
  "version": "1.115.0",
  "board": "esp32-wroom-4mb",
  "build_date": "2026-12-11T23:33:21Z",
  "sha256": "c214eb04462013972a588fd986a0de488f67d9bf0794b877177a2f9529a626dc",
  "size_bytes": 1572864,
  "partitions": {
    "ota_0": "0x190000",
    "ota_1": "0x310000",
    "factory": "0x10000"
  },
  "features": ["ethernet", "lora", "modbus", "can", "zigbee", "web", "ota_signed"],
  "signing": {
    "algorithm": "ECDSA-P256",
    "pubkey_sha256": "a1b2c3d4..."
  }
}
```

---

## 11. Uso en Proyectos Derivados

```bash
# 1. Generar claves una vez
openssl ecparam -genkey -name prime256v1 -noout -out ota_key.pem
openssl ec -in ota_key.pem -pubout -out ota_pubkey.pem

# 2. Incluir OTA_PUB_KEY en secrets.h (o config_master.h)
#define OTA_PUB_KEY "-----BEGIN PUBLIC KEY-----\nMFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEEVs/o5+uQbTjL3chynL4wXgUg2R9..."

# 3. En CI/CD (GitHub Actions), firmar cada release
- name: Sign firmware
  run: |
    SHA256=$(sha256sum firmware.bin | cut -d' ' -f1)
    SIG=$(openssl dgst -sha256 -sign ota_key.pem firmware.bin | base64 -w0)
    echo "SHA256=$SHA256" >> $GITHUB_ENV
    echo "SIGNATURE=$SIG" >> $GITHUB_ENV

# 4. gh release create con firmware.bin + manifest + notas
```

---

**FIN — Protocolo completo. Copiar a `docs/OTA_PROTOCOL.md` en tu proyecto.**