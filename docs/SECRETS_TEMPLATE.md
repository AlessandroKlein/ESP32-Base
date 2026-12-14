# Secrets Template — Referencia de Plantilla de Secretos

> **Archivo real:** `../include/secrets.h` (copiar desde `secrets.h.example`, **NO se sube a git**)

---

## Propósito

Almacena todas las credenciales sensibles fuera del código fuente:
- Credenciales WiFi
- API Keys
- Claves OTA (ECDSA/P-256)
- Configuración MQTT
- Certificados mTLS

---

## Estructura

```cpp
// WiFi
#define WIFI_SSID       "TU_SSID"
#define WIFI_PASS       "TU_PASSWORD"

// API Keys
#define BASE_API_KEY    "clave-api-larga-y-segura"
#define BASE_SERVER_KEY "clave-servidor-larga-y-segura"

// OTA Firmware Signing (ECDSA/P-256)
#define OTA_PUB_KEY \
"-----BEGIN PUBLIC KEY-----\n" \
"MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAE...\n" \
"-----END PUBLIC KEY-----"

// MQTT (opcional)
#define MQTT_HOST       "mqtt.example.com"
#define MQTT_PORT       8883
#define MQTT_USER       "usuario"
#define MQTT_PASS       "password"
#define MQTT_CLIENT_ID  "base-device-001"
#define MQTT_CA_CERT    ""  // Certificado CA PEM (opcional)

// Webhook (opcional)
#define WEBHOOK_URL     "https://central.example.com/api/v1/ingest"
#define WEBHOOK_KEY     "clave-webhook-secreta"

// Certificados mTLS (opcional)
#define MTLS_CA_CERT    ""
#define MTLS_CLIENT_CERT ""
#define MTLS_CLIENT_KEY  ""

// LoRa (opcional)
#define LORA_APP_EUI    "0000000000000000"
#define LORA_APP_KEY    "00000000000000000000000000000000"
#define LORA_DEV_EUI    "0000000000000000"
```

---

## Uso

1. **Copiar plantilla:**
   ```bash
   cp include/secrets.h.example include/secrets.h
   ```

2. **Editar `include/secrets.h`** con tus valores reales

3. **El archivo está en `.gitignore`** — nunca se sube al repositorio

---

## Generar Claves OTA

```bash
# Clave privada (guardar SEGURA - solo para firmar)
openssl ecparam -genkey -name prime256v1 -noout -out ota_key.pem

# Clave pública (poner en secrets.h → OTA_PUB_KEY)
openssl ec -in ota_key.pem -pubout -out ota_pubkey.pem
cat ota_pubkey.pem  # Copiar contenido completo
```

---

## Seguridad

| Archivo | Git | Notas |
|---------|-----|-------|
| `include/secrets.h` | ❌ Ignorado | Credenciales reales |
| `include/secrets.h.example` | ✅ Subido | Plantilla con valores ficticios |
| `.env` / `.env.local` | ❌ Ignorado | Desarrollo local |

---

## Referencias

- [Guía Rápida](GUIA.md#9-ota-actualización-de-firmware)
- [Arquitectura](ARCHITECTURE.md#4-seguridad-y-protección-de-datos-sensibles)
- [Versionado](VERSIONADO.md#41-preparación)