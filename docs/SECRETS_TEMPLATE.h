// =============================================================================
// ESP32-Base — Plantilla de Secretos (NO SUBIR SECRETS REALES)
// =============================================================================
// Copia este archivo a `include/secrets.h` y rellena con tus valores reales.
// `include/secrets.h` está en .gitignore y NUNCA se sube al repositorio.
//
// Uso en código:
//   #include "secrets.h"
//   WiFi.begin(WIFI_SSID, WIFI_PASS);
// =============================================================================

#pragma once

// --- WiFi ---
#define WIFI_SSID       "TU_SSID_AQUI"
#define WIFI_PASS       "TU_PASSWORD_AQUI"

// --- API Keys ---
#define BASE_API_KEY    "cambia-esta-clave-api-larga-y-segura"
#define BASE_SERVER_KEY "cambia-esta-clave-servidor-larga-y-segura"

// --- OTA Firmware Signing (ECDSA/P-256) ---
// Clave pública PEM (formato X.509 SubjectPublicKeyInfo, base64)
// Genera con: openssl ecparam -genkey -name prime256v1 -noout -out ota_key.pem
//             openssl ec -in ota_key.pem -pubout -out ota_pubkey.pem
#define OTA_PUB_KEY \
"-----BEGIN PUBLIC KEY-----\n" \
"MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEEVs/o5+uQbTjL3chynL4wXgUg2R9\n" \
"q9P0Kya5+G5YjQpZfF5qF0eJ0jK8YQeJ0jK8YQeJ0jK8YQeJ0jK8YQeJ0jK8YQ==\n" \
"-----END PUBLIC KEY-----"

// --- MQTT (opcional) ---
#define MQTT_HOST       "mqtt.example.com"
#define MQTT_PORT       8883
#define MQTT_USER       "usuario"
#define MQTT_PASS       "password"
#define MQTT_CLIENT_ID  "base-device-001"
#define MQTT_CA_CERT    ""  // Certificado CA en PEM (opcional, para TLS)

// --- Webhook / Servidor Central (opcional) ---
#define WEBHOOK_URL     "https://central.example.com/api/v1/ingest"
#define WEBHOOK_KEY     "clave-webhook-secreta"

// --- Certificados mTLS (opcional) ---
#define MTLS_CA_CERT    ""  // CA cert PEM
#define MTLS_CLIENT_CERT "" // Client cert PEM
#define MTLS_CLIENT_KEY  "" // Client key PEM

// --- LoRa (opcional) ---
#define LORA_APP_EUI    "0000000000000000"
#define LORA_APP_KEY    "00000000000000000000000000000000"
#define LORA_DEV_EUI    "0000000000000000"

#endif // SECRETS_H