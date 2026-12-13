#include "core/web/HttpServer.hpp"

#if SEMA_USE_WEB

#include <ArduinoJson.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <esp_system.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <mbedtls/md.h>
#include <mbedtls/pk.h>
#include <mbedtls/base64.h>
#include <LittleFS.h>
#include <SD.h>

#include "core/SemaCore.hpp"
#include "core/Time.hpp"
#include "base/core_hooks.h"

namespace base {

// Forward declaration for otaStateName
const char* otaStateName(esp_ota_img_states_t state);

// Verifica firma ECDSA/P-256 del firmware OTA
// otaPubKey: clave pública PEM (formato X.509 SubjectPublicKeyInfo)
// sha256: hash SHA-256 de la partición (32 bytes)
// signatureB64: firma en base64 (formato ASN.1 DER)
static bool verifyOtaSignature(const String& otaPubKey, const uint8_t* sha256, const String& signatureB64) {
  // Decodificar base64
  size_t sigLen = 0;
  // Primera llamada para obtener tamaño
  int ret = mbedtls_base64_decode(nullptr, 0, &sigLen,
                                  (const unsigned char*)signatureB64.c_str(), signatureB64.length());
  if (ret != MBEDTLS_ERR_BASE64_BUFFER_TOO_SMALL && ret != 0) {
    return false;
  }
  
  uint8_t* sig = (uint8_t*)malloc(sigLen);
  if (!sig) return false;
  
  ret = mbedtls_base64_decode(sig, sigLen, &sigLen,
                              (const unsigned char*)signatureB64.c_str(), signatureB64.length());
  if (ret != 0) {
    free(sig);
    return false;
  }
  
  // Parsear clave pública PEM
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  ret = mbedtls_pk_parse_public_key(&pk,
                                    (const unsigned char*)otaPubKey.c_str(),
                                    otaPubKey.length() + 1);
  if (ret != 0) {
    free(sig);
    mbedtls_pk_free(&pk);
    return false;
  }
  
  // Verificar firma ECDSA
  ret = mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, sha256, 32, sig, sigLen);
  
  free(sig);
  mbedtls_pk_free(&pk);
  
  return ret == 0;
}

namespace {

// Página de login (formulario de acceso al dashboard).
const char kLoginHtml[] PROGMEM = R"html(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SEMA — Acceso</title>
<style>
:root{--bg:#0b0e14;--card:#151b26;--bd:#263043;--fg:#e6edf3;--muted:#8b98a9;--acc:#3b82f6}
body.light{--bg:#f4f6fb;--card:#fff;--bd:#d9dee8;--fg:#1f2733;--muted:#5b6673;--acc:#2563eb}
*{box-sizing:border-box}
body{font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--fg);display:flex;align-items:center;justify-content:center;min-height:100vh;margin:0;padding:1rem;transition:background .2s,color .2s}
form{background:var(--card);border:1px solid var(--bd);padding:2rem 1.8rem;border-radius:14px;width:100%;max-width:340px;box-shadow:0 8px 30px rgba(0,0,0,.25)}
h1{margin:0 0 .2rem;font-size:1.4rem;letter-spacing:.02em}
p.sub{color:var(--muted);font-size:.85rem;margin:0 0 1.4rem}
label{display:block;font-size:.78rem;color:var(--muted);margin:.9rem 0 .3rem}
input{display:block;width:100%;box-sizing:border-box;padding:.62rem .7rem;border:1px solid var(--bd);border-radius:8px;background:var(--bg);color:var(--fg);font-size:.95rem;transition:border-color .15s,box-shadow .15s}
input:focus{outline:none;border-color:var(--acc);box-shadow:0 0 0 3px rgba(59,130,246,.25)}
button{width:100%;padding:.66rem;margin-top:1.2rem;border:0;border-radius:8px;background:var(--acc);color:#fff;cursor:pointer;font-size:.95rem;font-weight:600;transition:opacity .15s,transform .15s}
button:hover{opacity:.92}
button:active{transform:scale(.98)}
:focus-visible{outline:2px solid var(--acc);outline-offset:2px}
</style>
</head>
<body>
<form method="POST" action="/login" autocomplete="off">
<h1>SEMA</h1>
<p class="sub">Acceso al dashboard</p>
<label for="username">Usuario</label>
<input type="text" id="username" name="username" value="admin" autocomplete="username">
<label for="password">Contraseña</label>
<input type="password" id="password" name="password" autofocus autocomplete="current-password">
<button type="submit">Entrar</button>
</form>
<script>
try{if(localStorage.getItem('sema_theme')==='light')document.body.classList.add('light')}catch(e){}
</script>
</body>
</html>
)html";
}  // namespace

static const uint32_t kSessionTimeoutMs = 3600000UL;  // 1 h de sesión (deslizante)

void HttpServer::begin(SemaCore& core) {
  core_ = &core;

  server_.on("/", HTTP_GET, [this]() { onRoot(); });
  server_.on("/config/network", HTTP_GET, [this]() { onNetworkPage(); });
  server_.on("/config/security", HTTP_GET, [this]() { onSecurityPage(); });
  server_.on("/config/system", HTTP_GET, [this]() { onSystemPage(); });
  server_.on("/config/wind", HTTP_GET, [this]() { onWindPage(); });
  server_.on("/config/sensors", HTTP_GET, [this]() { onSensorsPage(); });
  server_.on("/sensors", HTTP_GET, [this]() { onSensorsViewPage(); });
  server_.on("/events", HTTP_GET, [this]() { onEventsPage(); });
  server_.on("/api/v1/status", HTTP_GET, [this]() { onStatus(); });
  server_.on("/api/v1/health", HTTP_GET, [this]() { onHealth(); });
  server_.on("/api/v1/health/reset", HTTP_POST, [this]() { onHealthReset(); });
  server_.on("/api/v1/health/reeval", HTTP_POST, [this]() { onHealthReeval(); });
  server_.on("/api/v1/mdns", HTTP_GET, [this]() { onMdns(); });
  server_.on("/api/v1/system", HTTP_GET, [this]() { onSystem(); });
  server_.on("/api/v1/config", HTTP_GET, [this]() { onConfig(); });
  server_.on("/api/v1/config", HTTP_PUT, [this]() { onConfigPut(); });
  server_.on("/api/v1/config/network", HTTP_POST, [this]() { onConfigNetwork(); });
  server_.on("/api/v1/config/system", HTTP_POST, [this]() { onConfigSystem(); });
  server_.on("/api/v1/config/sensors", HTTP_POST, [this]() { onConfigSensors(); });
  server_.on("/api/v1/config/io", HTTP_POST, [this]() { onConfigIo(); });
  server_.on("/api/v1/config/buses", HTTP_POST, [this]() { onConfigBuses(); });
  server_.on("/api/v1/wifi/scan", HTTP_GET, [this]() { onWifiScan(); });
  server_.on("/api/v1/security/keys", HTTP_POST, [this]() { onApiKeys(); });
  server_.on("/api/v1/update/check", HTTP_GET, [this]() { onUpdateCheck(); });
  server_.on("/api/v1/backup", HTTP_GET, [this]() { onBackup(); });
  server_.on("/api/v1/backup", HTTP_POST, [this]() { onConfigPut(); });
  server_.on("/login", HTTP_POST, [this]() { onLoginPost(); });
  server_.on("/login", HTTP_GET, [this]() { onLoginPage(); });
  server_.on("/logout", HTTP_GET, [this]() { onLogout(); });
  server_.on("/api/v1/restart", HTTP_POST, [this]() { onRestart(); });
  server_.on("/api/v1/ota", HTTP_POST, [this]() { onOta(); }, [this]() { onOtaUpload(); });
  server_.on("/api/v1/ota/rollback", HTTP_POST, [this]() { onOtaRollback(); });
  server_.on("/api/v1/ota/check", HTTP_GET, [this]() { onOtaCheck(); });
  server_.on("/api/v1/ota/download", HTTP_GET, [this]() { onOtaDownload(); });
  server_.on("/api/v1/ota/status", HTTP_GET, [this]() { onOtaStatus(); });
  server_.on("/api/v1/ota/mtls", HTTP_GET, [this]() { onOtaMtlsConfig(); });
  server_.on("/api/v1/ota/mtls", HTTP_POST, [this]() { onOtaMtlsConfig(); });
  server_.on("/api/v1/ota/binary", HTTP_GET, [this]() { onOtaGetBinary(); });
  server_.on("/api/v1/capabilities", HTTP_GET, [this]() { onCapabilities(); });
  server_.on("/api/v1/network", HTTP_GET, [this]() { onNetwork(); });
  server_.on("/api/v1/energy", HTTP_GET, [this]() { onEnergy(); });
  server_.on("/api/v1/diagnostics", HTTP_GET, [this]() { onDiagnostics(); });
  server_.on("/api/v1/sensors", HTTP_GET, [this]() { onSensors(); });
  server_.on("/api/v1/forecast", HTTP_GET, [this]() { onForecast(); });
  server_.on("/api/v1/wind/north", HTTP_POST, [this]() { onWindNorth(); });
  server_.on("/api/v1/wind/resistors", HTTP_POST, [this]() { onWindResistors(); });
  server_.on("/api/v1/history", HTTP_GET, [this]() { onHistory(); });
  server_.on("/api/v1/events", HTTP_GET, [this]() { onEvents(); });
  server_.on("/api/v1/alarms", HTTP_GET, [this]() { onAlarms(); });
  server_.on("/api/v1/gpio", HTTP_GET, [this]() { onGpio(); });
  server_.on("/api/v1/gpio", HTTP_POST, [this]() { onGpioWrite(); });
  server_.on("/api/v1/shift", HTTP_GET, [this]() { onShift(); });
  server_.on("/api/v1/shift", HTTP_POST, [this]() { onShiftWrite(); });
#if SEMA_USE_MCP23S17
  server_.on("/api/v1/mcp23s17", HTTP_GET, [this]() { onMcp23s17(); });
  server_.on("/api/v1/mcp23s17", HTTP_POST, [this]() { onMcp23s17Write(); });
#endif
#if SEMA_USE_PCA9685
  server_.on("/api/v1/pca9685", HTTP_GET, [this]() { onPca9685(); });
  server_.on("/api/v1/pca9685", HTTP_POST, [this]() { onPca9685Write(); });
#endif
#if SEMA_USE_PCF8574
  server_.on("/api/v1/pcf8574", HTTP_GET, [this]() { onPcf8574(); });
  server_.on("/api/v1/pcf8574", HTTP_POST, [this]() { onPcf8574Write(); });
#endif
#if SEMA_USE_SC16IS752
  server_.on("/api/v1/sc16is752", HTTP_GET, [this]() { onSc16is752(); });
  server_.on("/api/v1/sc16is752", HTTP_POST, [this]() { onSc16is752Write(); });
#endif
#if SEMA_USE_SC18IS602B
  server_.on("/api/v1/sc18is602b", HTTP_GET, [this]() { onSc18is602b(); });
  server_.on("/api/v1/sc18is602b", HTTP_POST, [this]() { onSc18is602bWrite(); });
#endif
#if SEMA_USE_TCA9548A
  server_.on("/api/v1/tca9548a", HTTP_GET, [this]() { onTca9548a(); });
  server_.on("/api/v1/tca9548a", HTTP_POST, [this]() { onTca9548aWrite(); });
#endif
#if SEMA_USE_ADS1115
  server_.on("/api/v1/ads1115", HTTP_GET, [this]() { onAds1115(); });
  server_.on("/api/v1/ads1115", HTTP_POST, [this]() { onAds1115Write(); });
#endif
#if SEMA_USE_MODBUS
  server_.on("/api/v1/modbus", HTTP_GET, [this]() { onModbus(); });
#endif
#if SEMA_USE_MODBUS_TCP
  server_.on("/api/v1/modbus_tcp", HTTP_GET, [this]() { onModbusTcp(); });
#endif
#if SEMA_USE_BACNET
  server_.on("/api/v1/bacnet", HTTP_GET, [this]() { onBacnet(); });
#endif
#if SEMA_USE_MESH_ESPNOW
  server_.on("/api/v1/mesh", HTTP_GET, [this]() { onMesh(); });
#endif
#if SEMA_USE_CAN
  server_.on("/api/v1/can", HTTP_GET, [this]() { onCan(); });
  server_.on("/api/v1/can", HTTP_POST, [this]() { onCanWrite(); });
#endif
#if SEMA_USE_LORA
  server_.on("/api/v1/lora", HTTP_GET, [this]() { onLora(); });
  server_.on("/api/v1/lora", HTTP_POST, [this]() { onLoraWrite(); });
#endif
#if SEMA_USE_ZIGBEE
  server_.on("/api/v1/zigbee", HTTP_GET, [this]() { onZigbee(); });
  server_.on("/api/v1/zigbee", HTTP_POST, [this]() { onZigbeeWrite(); });
#endif
  server_.onNotFound([this]() { onNotFound(); });

  // Token de sesión aleatorio (login web).
  uint32_t r1 = esp_random();
  uint32_t r2 = esp_random();
  char token[24];
  snprintf(token, sizeof(token), "%08lx%08lx", static_cast<unsigned long>(r1),
           static_cast<unsigned long>(r2));
  sessionToken_ = token;

  static const char* kHeaders[] = {"X-API-Key", "Cookie"};
  server_.collectHeaders(kHeaders, 2);

  server_.begin();
  ws_.begin();
}

void HttpServer::loop() {
  server_.handleClient();
  ws_.loop();
}

void HttpServer::broadcastMeasurements(const std::vector<Measurement>& measurements) {
  if (ws_.connectedClients() == 0) {
    return;
  }

  DynamicJsonDocument doc(8192);
  doc["type"] = "measurements";
  JsonArray arr = doc.createNestedArray("data");
  for (const Measurement& m : measurements) {
    JsonObject o = arr.createNestedObject();
    o["sensor_id"] = m.sensorId;
    o["channel_id"] = m.channelId;
    o["measurement"] = m.measurement;
    o["value"] = m.value;
    o["unit"] = m.unit;
    o["quality"] = qualityName(m.quality);
    o["sequence"] = m.sequence;
  }
  String out;
  serializeJson(doc, out);
  ws_.broadcastTXT(out.c_str());
}

void HttpServer::onRoot() {
  // Dashboard siempre visible. Si no hay sesión, se inyecta SEMA_AUTH=false y el
  // JS oculta el menú/los controles de edición (solo tema + login).
  const bool authed = webAuthed();

  static const char kIndexHtml[] PROGMEM = R"html(<!doctype html><html lang="es"><head><meta charset="utf-8"><meta content="width=device-width, initial-scale=1" name="viewport"><title>SEMA</title><style>:root { --bg: #0b0e14; --bg-elevated: #151b26; --bg-hover: #1e293b; --border: #263043; --fg: #f1f5f9; --fg-muted: #94a3b8; --fg-subtle: #64748b; --acc: #06b6d4; --acc-hover: #22d3ee; --acc-soft: rgba(6, 182, 212, 0.12); --ok: #10b981; --ok-soft: rgba(16, 185, 129, 0.12); --err: #ef4444; --err-soft: rgba(239, 68, 68, 0.12); --warn: #f59e0b; --warn-soft: rgba(245, 158, 11, 0.12); --shadow-sm: 0 1px 2px rgba(0,0,0,0.3); --shadow: 0 4px 12px rgba(0,0,0,0.35); --shadow-lg: 0 12px 28px rgba(0,0,0,0.4); --radius-sm: 8px; --radius: 12px; --radius-lg: 16px; --transition: 160ms ease; } body.light { --bg: #f8fafc; --bg-elevated: #ffffff; --bg-hover: #f1f5f9; --border: #e2e8f0; --fg: #0f172a; --fg-muted: #64748b; --fg-subtle: #94a3b8; --acc: #0891b2; --acc-hover: #06b6d4; --acc-soft: rgba(8, 145, 178, 0.12); --ok: #059669; --ok-soft: rgba(5, 150, 105, 0.12); --err: #dc2626; --err-soft: rgba(220, 38, 38, 0.12); --warn: #d97706; --warn-soft: rgba(217, 120, 6, 0.12); --shadow-sm: 0 1px 2px rgba(0,0,0,0.06); --shadow: 0 4px 12px rgba(0,0,0,0.08); --shadow-lg: 0 12px 28px rgba(0,0,0,0.1); } * { box-sizing: border-box; } html { font-size: 14px; } body { margin: 0; padding: 0; min-height: 100vh; background: var(--bg); color: var(--fg); font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, "Helvetica Neue", Arial, sans-serif; line-height: 1.5; -webkit-font-smoothing: antialiased; -moz-osx-font-smoothing: grayscale; transition: background var(--transition), color var(--transition); } img { max-width: 100%; height: auto; display: block; } a { color: var(--acc); text-decoration: none; transition: color var(--transition); } a:hover { color: var(--acc-hover); } :focus-visible { outline: 2px solid var(--acc); outline-offset: 2px; } .skip-link { position: absolute; top: -100%; left: 1rem; padding: 0.5rem 1rem; background: var(--acc); color: #0b0e14; border-radius: var(--radius-sm); z-index: 100; transition: top var(--transition); } .skip-link:focus { top: 1rem; } /* Layout */ .wrapper { max-width: 1200px; margin: 0 auto; padding: 1.5rem 1rem; } /* Header */ .header { display: flex; align-items: center; justify-content: space-between; gap: 1rem; flex-wrap: wrap; margin-bottom: 1.5rem; padding-bottom: 1rem; border-bottom: 1px solid var(--border); } .brand { display: flex; align-items: center; gap: 0.75rem; text-decoration: none; color: var(--fg); } .brand:hover { color: var(--fg); } .brand-icon { width: 40px; height: 40px; border-radius: var(--radius); background: linear-gradient(135deg, var(--acc), #0ea5e9); display: flex; align-items: center; justify-content: center; font-size: 1.25rem; box-shadow: var(--shadow); } .brand-text { display: flex; flex-direction: column; line-height: 1.2; } .brand-name { font-size: 1.25rem; font-weight: 700; letter-spacing: -0.02em; } .brand-tagline { font-size: 0.7rem; color: var(--fg-muted); text-transform: uppercase; letter-spacing: 0.05em; } .header-actions { display: flex; align-items: center; gap: 0.5rem; flex-wrap: wrap; } .btn { display: inline-flex; align-items: center; justify-content: center; gap: 0.5rem; padding: 0.5rem 1rem; font-size: 0.875rem; font-weight: 500; font-family: inherit; border: 1px solid transparent; border-radius: var(--radius); cursor: pointer; transition: all var(--transition); text-decoration: none; } .btn:focus-visible { outline: 2px solid var(--acc); outline-offset: 2px; } .btn-primary { background: var(--acc); color: #0b0e14; border-color: var(--acc); } .btn-primary:hover { background: var(--acc-hover); } .btn-secondary { background: var(--bg-elevated); color: var(--fg); border-color: var(--border); } .btn-secondary:hover { background: var(--bg-hover); border-color: var(--fg-muted); } .btn-ghost { background: transparent; color: var(--fg-muted); border-color: transparent; } .btn-ghost:hover { background: var(--bg-hover); color: var(--fg); } .btn-sm { padding: 0.375rem 0.75rem; font-size: 0.8125rem; } .btn-icon { padding: 0.5rem; } .nav-link { display: inline-flex; align-items: center; gap: 0.375rem; padding: 0.375rem 0.75rem; font-size: 0.875rem; font-weight: 500; color: var(--fg-muted); border-radius: var(--radius); text-decoration: none; transition: all var(--transition); } .nav-link:hover { color: var(--fg); background: var(--bg-hover); } .nav-link.active { color: var(--acc); background: var(--acc-soft); } .nav-link svg { width: 1.125rem; height: 1.125rem; flex-shrink: 0; } /* Navigation */ .nav { display: flex; align-items: center; gap: 0.25rem; flex-wrap: wrap; margin-bottom: 1.5rem; } /* Sections */ .section { margin-bottom: 1.5rem; } .section-header { display: flex; align-items: center; justify-content: space-between; gap: 1rem; flex-wrap: wrap; margin-bottom: 1rem; } .section-title { display: flex; align-items: center; gap: 0.5rem; font-size: 1.125rem; font-weight: 600; color: var(--fg); margin: 0; } .section-title svg { width: 1.25rem; height: 1.25rem; color: var(--acc); flex-shrink: 0; } .section-desc { color: var(--fg-subtle); font-size: 0.875rem; margin: 0; } .section-actions { display: flex; gap: 0.5rem; flex-wrap: wrap; } /* Cards Grid */ .cards-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(240px, 1fr)); gap: 1rem; } @media (max-width: 768px) { .cards-grid { grid-template-columns: 1fr; } } /* Sensor Card */ .sensor-card { background: var(--bg-elevated); border: 1px solid var(--border); border-radius: var(--radius); padding: 1.25rem; transition: all var(--transition); position: relative; overflow: hidden; } .sensor-card::before { content: ""; position: absolute; top: 0; left: 0; right: 0; height: 3px; background: linear-gradient(90deg, var(--acc), #0ea5e9); opacity: 0; transition: opacity var(--transition); } .sensor-card:hover { border-color: var(--fg-muted); box-shadow: var(--shadow); transform: translateY(-2px); } .sensor-card:hover::before { opacity: 1; } .sensor-card-header { display: flex; align-items: flex-start; justify-content: space-between; gap: 0.75rem; margin-bottom: 0.75rem; } .sensor-card-label { font-size: 0.6875rem; font-weight: 600; text-transform: uppercase; letter-spacing: 0.05em; color: var(--fg-subtle); } .sensor-card-source { font-size: 0.6875rem; color: var(--fg-subtle); background: var(--bg-hover); padding: 0.125rem 0.5rem; border-radius: 999px; white-space: nowrap; } .sensor-card-value { font-size: 2rem; font-weight: 700; font-family: "SF Mono", "Fira Code", "Monaco", "Cascadia Code", monospace; color: var(--fg); line-height: 1.2; margin-bottom: 0.25rem; } .sensor-card-unit { font-size: 0.75rem; font-weight: 400; color: var(--fg-muted); margin-left: 0.25rem; } .sensor-card-quality { display: inline-flex; align-items: center; gap: 0.25rem; font-size: 0.6875rem; font-weight: 500; padding: 0.1875rem 0.5rem; border-radius: 999px; } .sensor-card-quality.valid { background: var(--ok-soft); color: var(--ok); } .sensor-card-quality.invalid { background: var(--err-soft); color: var(--err); } .sensor-card-quality.stale { background: var(--warn-soft); color: var(--warn); } .sensor-card-quality::before { content: ""; width: 6px; height: 6px; border-radius: 50%; background: currentColor; } /* Forecast Card */ .forecast-card { background: var(--bg-elevated); border: 1px solid var(--border); border-radius: var(--radius); padding: 1.25rem; transition: all var(--transition); } .forecast-card:hover { border-color: var(--fg-muted); box-shadow: var(--shadow); } .forecast-card-header { display: flex; align-items: center; justify-content: space-between; gap: 0.75rem; margin-bottom: 1rem; padding-bottom: 0.75rem; border-bottom: 1px solid var(--border); } .forecast-card-title { font-size: 0.75rem; font-weight: 600; text-transform: uppercase; letter-spacing: 0.05em; color: var(--fg-subtle); } .forecast-row { display: flex; align-items: center; justify-content: space-between; gap: 0.75rem; padding: 0.5rem 0; font-size: 0.875rem; } .forecast-row:not(:last-child) { border-bottom: 1px solid var(--border); } .forecast-time { color: var(--fg-subtle); font-variant-numeric: tabular-nums; white-space: nowrap; } .forecast-value { font-weight: 600; color: var(--fg); font-variant-numeric: tabular-nums; } .forecast-conf { color: var(--fg-muted); font-size: 0.75rem; } /* Status Cards */ .status-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 1rem; margin-bottom: 1.5rem; } @media (max-width: 640px) { .status-grid { grid-template-columns: 1fr; } } .status-card { background: var(--bg-elevated); border: 1px solid var(--border); border-radius: var(--radius); padding: 1.25rem; } .status-card-icon { width: 2.5rem; height: 2.5rem; border-radius: var(--radius-sm); display: flex; align-items: center; justify-content: center; font-size: 1.25rem; margin-bottom: 0.75rem; } .status-card-icon.acc { background: var(--acc-soft); color: var(--acc); } .status-card-icon.ok { background: var(--ok-soft); color: var(--ok); } .status-card-icon.warn { background: var(--warn-soft); color: var(--warn); } .status-card-label { font-size: 0.75rem; color: var(--fg-subtle); text-transform: uppercase; letter-spacing: 0.05em; margin-bottom: 0.25rem; } .status-card-value { font-size: 1.5rem; font-weight: 700; font-family: "SF Mono", "Fira Code", "Monaco", "Cascadia Code", monospace; color: var(--fg); } /* Empty State */ .empty-state { text-align: center; padding: 3rem 1.5rem; color: var(--fg-muted); } .empty-state svg { width: 3rem; height: 3rem; margin: 0 auto 1rem; opacity: 0.5; } .empty-state-title { font-size: 1rem; font-weight: 600; color: var(--fg); margin-bottom: 0.5rem; } /* Footer */ .footer { margin-top: 2rem; padding-top: 1.5rem; border-top: 1px solid var(--border); text-align: center; font-size: 0.75rem; color: var(--fg-subtle); } /* Loading */ .loading { display: inline-flex; align-items: center; gap: 0.5rem; color: var(--fg-muted); font-size: 0.875rem; } .spinner { width: 1rem; height: 1rem; border: 2px solid var(--border); border-top-color: var(--acc); border-radius: 50%; animation: spin 0.8s linear infinite; } @keyframes spin { to { transform: rotate(360deg); } } /* Public Bar */ .public-bar { display: none; align-items: center; justify-content: center; gap: 1rem; padding: 1rem; margin-bottom: 1rem; background: var(--bg-elevated); border: 1px solid var(--border); border-radius: var(--radius); }</style></head><body><a class="skip-link" href="#main">Saltar al contenido principal</a><div class="wrapper"><header class="header" role="banner"><a aria class="brand" href="/"-label="SEMA - Inicio"><span aria class="brand-icon"-hidden="true"><svg fill="none" height="24" stroke stroke="currentColor" viewBox="0 0 24 24" width="24"-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M12 2v20M17 5H9.5a3.5 3.5 0 0 0 0 7h5a3.5 3.5 0 0 1 0 7H6"/></svg></span><span class="brand-text"><span class="brand-name">SEMA</span><span class="brand-tagline">Estación Meteorológica</span></span></a><div class="header-actions"><nav aria class="nav" id="mainNav"-label="Navegación principal" style="display: flex;"><a class="nav-link active" data href="/"-i18n="dashboard"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><rect height="7" rx="1" width="7" x="3" y="3"/><rect height="7" rx="1" width="7" x="14" y="3"/><rect height="7" rx="1" width="7" x="3" y="14"/><rect height="7" rx="1" width="7" x="14" y="14"/></svg><span>Dashboard</span></a><a class="nav-link" data href="/sensors"-i18n="sensors"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><path d="M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z"/><circle cx="12" cy="12" r="3"/></svg><span>Sensores</span></a><a class="nav-link" data href="/events"-i18n="events"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><path d="M18 8A6 6 0 0 0 6 8c0 7-3 9-3 9h18s-3-2-3-9"/><path d="M13.73 21a2 2 0 0 1-3.46 0"/></svg><span>Eventos</span></a><a class="nav-link" data href="/config/network"-i18n="network"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><rect height="20" rx="2" width="20" x="2" y="2"/><path d="M16 11.37A4 4 0 1 1 12.63 8 4 4 0 0 1 16 11.37z"/><line x1="17.5" x2="17.51" y1="6.5" y2="6.5"/><line x1="6.5" x2="6.51" y1="17.5" y2="17.5"/></svg><span>Red</span></a><a class="nav-link" data href="/config/sensors"-i18n="config"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 0 1 0 2.83 2 2 0 0 1-2.83 0l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-2 2 2 2 0 0 1-2-2v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 0 1-2.83 0 2 2 0 0 1 0-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1-2-2 2 2 0 0 1 2-2h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 0 1 0-2.83 2 2 0 0 1 2.83 0l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 2-2 2 2 0 0 1 2 2v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 0 1 2.83 0 2 2 0 0 1 0 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 2 2 2 2 0 0 1-2 2h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg><span>Config</span></a><a class="nav-link" data href="/config/security"-i18n="security"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><rect height="14" rx="2" width="20" x="2" y="4"/><path d="M8 18V4a2 2 0 0 1 2-2h4a2 2 0 0 1 2 2v14"/><circle cx="12" cy="11" r="2"/></svg><span>Seguridad</span></a><a class="nav-link" data href="/config/wind"-i18n="wind"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><circle cx="12" cy="12" r="10"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M4.93 19.07l1.41-1.41M17.66 6.34l1.41-1.41"/></svg><span>Veleta</span></a><a class="nav-link" data href="/config/system"-i18n="system"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 0 1 0 2.83 2 2 0 0 1-2.83 0l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-2 2 2 2 0 0 1-2-2v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 0 1-2.83 0 2 2 0 0 1 0-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1-2-2 2 2 0 0 1 2-2h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 0 1 0-2.83 2 2 0 0 1 2.83 0l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 2-2 2 2 0 0 1 2 2v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 0 1 2.83 0 2 2 0 0 1 0 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 2 2 2 2 0 0 1-2 2h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg><span>Sistema</span></a></nav><div class="header-actions" style="display: flex; align-items: center; gap: 0.5rem;"><button aria class="btn btn-ghost btn-sm btn-icon" onclick="toggleLang()"-label="Cambiar idioma" title="Idioma"><svg fill="none" height="18" stroke stroke="currentColor" viewBox="0 0 24 24" width="18"-width="2"><circle cx="12" cy="12" r="10"/><line x1="2" x2="22" y1="12" y2="12"/><path d="M12 2a15.3 15.3 0 0 1 4 10 15.3 15.3 0 0 1-4 10 15.3 15.3 0 0 1-4-10 15.3 15.3 0 0 1 4-10z"/></svg></button><button aria class="btn btn-ghost btn-sm btn-icon" onclick="toggleTheme()"-label="Cambiar tema" title="Tema"><svg fill="none" height="18" id="themeIcon" stroke stroke="currentColor" viewBox="0 0 24 24" width="18"-width="2"><circle cx="12" cy="12" r="5"/><line x1="12" x2="12" y1="1" y2="3"/><line x1="12" x2="12" y1="21" y2="23"/><line x1="4.22" x2="5.64" y1="4.22" y2="5.64"/><line x1="18.36" x2="19.78" y1="18.36" y2="19.78"/><line x1="1" x2="3" y1="12" y2="12"/><line x1="21" x2="23" y1="12" y2="12"/><line x1="4.22" x2="5.64" y1="19.78" y2="18.36"/><line x1="18.36" x2="19.78" y1="5.64" y2="4.22"/></svg></button><a class="btn btn-ghost btn-sm" data href="/logout" style="color: var(--err);"-i18n="logout"><svg fill="none" height="16" stroke stroke="currentColor" viewBox="0 0 24 24" width="16"-width="2"><path d="M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4"/><polyline points="16 17 21 12 16 7"/><line x1="21" x2="9" y1="12" y2="12"/></svg>Salir</a></div></div></header><div aria class="public-bar" id="publicBar"-hidden="true"><button aria class="btn btn-ghost btn-sm" onclick="toggleTheme()"-label="Cambiar tema"><svg fill="none" height="18" stroke stroke="currentColor" viewBox="0 0 24 24" width="18"-width="2"><circle cx="12" cy="12" r="5"/><line x1="12" x2="12" y1="1" y2="3"/><line x1="12" x2="12" y1="21" y2="23"/><line x1="4.22" x2="5.64" y1="4.22" y2="5.64"/><line x1="18.36" x2="19.78" y1="18.36" y2="19.78"/><line x1="1" x2="3" y1="12" y2="12"/><line x1="21" x2="23" y1="12" y2="12"/><line x1="4.22" x2="5.64" y1="19.78" y2="18.36"/><line x1="18.36" x2="19.78" y1="5.64" y2="4.22"/></svg></button><a class="btn btn-primary btn-sm" data href="/login"-i18n="login">🔐 Iniciar sesión</a></div><main id="main" role="main"><section aria class="section"-labelledby="status-title"><header class="section-header"><h2 class="section-title" id="status-title"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><path d="M22 11.08V12a10 10 0 1 1-5.93-9.14"/><polyline points="22 4 12 14.01 9 11.01"/></svg><span data-i18n="status">Estado de la Estación</span></h2></header><div class="status-grid" id="statusCards"><div aria class="status-card"-label="Estado del sistema"><div aria class="status-card-icon acc"-hidden="true"><svg fill="none" height="24" stroke stroke="currentColor" viewBox="0 0 24 24" width="24"-width="2"><circle cx="12" cy="12" r="10"/></div><div class="status-card-label" data-i18n="system">Sistema</div><div class="status-card-value" id="sysStatus">—</div></div><div aria class="status-card"-label="Uptime"><div aria class="status-card-icon ok"-hidden="true"><svg fill="none" height="24" stroke stroke="currentColor" viewBox="0 0 24 24" width="24"-width="2"><circle cx="12" cy="12" r="10"/><polyline points="12 6 12 12 16 14"/></div><div class="status-card-label" data-i18n="uptime">Actividad</div><div class="status-card-value" id="uptime">—</div></div><div aria class="status-card"-label="Memoria libre"><div aria class="status-card-icon warn"-hidden="true"><svg fill="none" height="24" stroke stroke="currentColor" viewBox="0 0 24 24" width="24"-width="2"><rect height="16" rx="2" width="20" x="2" y="4"/><path d="M6 8h16M6 12h12M6 16h8"/></div><div class="status-card-label" data-i18n="freeHeap">Memoria</div><div class="status-card-value" id="freeHeap">—</div></div><div aria class="status-card"-label="Sensores activos"><div aria class="status-card-icon acc"-hidden="true"><svg fill="none" height="24" stroke stroke="currentColor" viewBox="0 0 24 24" width="24"-width="2"><path d="M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z"/><circle cx="12" cy="12" r="3"/></div><div class="status-card-label" data-i18n="sensors">Sensores</div><div class="status-card-value" id="sensorCount">—</div></div></div></section><section aria class="section"-labelledby="sensors-title"><header class="section-header"><h2 class="section-title" id="sensors-title"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><path d="M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z"/><circle cx="12" cy="12" r="3"/></svg><span data-i18n="sensors">Sensores Conectados</span></h2></header><div class="cards-grid" id="sensorCards"><div class="loading"><div class="spinner"></div><span data-i18n="loading">Cargando…</span></div></div></section><section aria class="section"-labelledby="forecast-title"><header class="section-header"><h2 class="section-title" id="forecast-title"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><path d="M13 2L3 14h9l-1 8 10-12h9l1-8z"/></svg><span data-i18n="forecast">Predicción</span></h2><p class="section-desc" data-i18n="forecastDesc">Tendencia estimada de temperatura, humedad y lluvia.</p></header><div class="cards-grid" id="forecastList"><div class="loading"><div class="spinner"></div><span data-i18n="loading">Cargando…</span></div></div></section><section aria class="section"-labelledby="diag-title"><header class="section-header"><h2 class="section-title" id="diag-title"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="2"><circle cx="12" cy="12" r="10"/><path d="M12 6v6l4 2"/></svg><span data-i18n="diagnostics">Diagnóstico Rápido</span></h2></header><div class="status-grid" id="diagCards"><div aria class="status-card"-label="mDNS"><div aria class="status-card-icon acc"-hidden="true"><svg fill="none" height="24" stroke stroke="currentColor" viewBox="0 0 24 24" width="24"-width="2"><path d="M21 2H3c-1.1 0-2 .9-2 2v14c0 1.1.9 2 2 2h18c1.1 0 2-.9 2-2V5c0-1.1-.9-2-2-2z"/><path d="M18 13h-5"/><path d="M15 10h8"/><path d="M12 16h11"/><path d="M9 19h14"/></svg><div class="status-card-label" data-i18n="mdns">mDNS</div><div class="status-card-value" id="mdnsStatus">—</div></div><div aria class="status-card"-label="Salud"><div aria class="status-card-icon ok"-hidden="true"><svg fill="none" height="24" stroke stroke="currentColor" viewBox="0 0 24 24" width="24"-width="2"><path d="M22 11.08V12a10 10 0 1 1-5.93-9.14"/><polyline points="22 4 12 14.01 9 11.01"/></div><div class="status-card-label" data-i18n="health">Salud</div><div class="status-card-value" id="healthStatus">—</div></div><div aria class="status-card"-label="Eventos"><div aria class="status-card-icon warn"-hidden="true"><svg fill="none" height="24" stroke stroke="currentColor" viewBox="0 0 24 24" width="24"-width="2"><path d="M10.29 3.86L1.82 18a2 2 0 0 0 1.71 3h16.94a2 2 0 0 0 1.71-3L13.71 3.86a2 2 0 0 0-3.42 0z"/><line x1="12" x2="12" y1="9" y2="13"/><line x1="12" x2="12.01" y1="17" y2="17"/></svg><div class="status-card-label" data-i18n="events">Eventos</div><div class="status-card-value" id="eventsCount">—</div></div><div aria class="status-card"-label="Versión"><div aria class="status-card-icon warn"-hidden="true"><svg fill="none" height="24" stroke stroke="currentColor" viewBox="0 0 24 24" width="24"-width="2"><polyline points="4 17 4 7 10 7 10 3"/><line x1="12" x2="20" y1="17" y2="7"/><line x1="20" x2="20" y1="7" y2="17"/><line x1="4" x2="20" y1="21" y2="21"/></svg><div class="status-card-label" data-i18n="firmware">Firmware</div><div class="status-card-value" id="fwVersion">—</div></div></div></section></main><footer class="footer" role="contentinfo"><span id="foot">SEMA v—</span></footer></div><script>const MEAS = __MEAS_LABELS__; function measLabel(m) { const e = MEAS[m]; return e ? e[0] : m; } function fmtVal(v) { const n = Number(v); return isFinite(n) ? n.toFixed(2) : String(v); } function fmtTime(sec) { if (sec< 60) return sec + 's';
  const m = Math.floor(sec / 60);
  if (m < 60) return m + 'm';
  const h = Math.floor(m / 60);
  return h + 'h ' + (m % 60) + 'm';
}
function toggleTheme() {
  document.body.classList.toggle('light');
  try { localStorage.setItem('sema_theme', document.body.classList.contains('light') ? 'light' : 'dark'); } catch (e) {}
}
try { if (localStorage.getItem('sema_theme') === 'light') document.body.classList.add('light'); } catch (e) {}

const I18N = {
  es: { dashboard:'Dashboard', sensors:'Sensores', events:'Eventos', network:'Red', config:'Config', security:'Seguridad', wind:'Veleta', system:'Sistema', logout:'Salir', loading:'Cargando…', status:'Estado de la Estación', uptime:'Actividad', freeHeap:'Memoria', sensors:'Sensores', forecast:'Predicción', forecastDesc:'Tendencia estimada de temperatura, humedad y lluvia.', diagnostics:'Diagnóstico Rápido', mdns:'mDNS', health:'Salud', events:'Eventos', firmware:'Firmware', login:'Iniciar sesión' },
  en: { dashboard:'Dashboard', sensors:'Sensors', events:'Events', network:'Network', config:'Config', security:'Security', wind:'Wind Vane', system:'System', logout:'Log out', loading:'Loading…', status:'Station Status', uptime:'Uptime', freeHeap:'Free Heap', sensors:'Sensors', forecast:'Forecast', forecastDesc:'Estimated trend for temperature, humidity, and rain.', diagnostics:'Quick Diagnostics', mdns:'mDNS', health:'Health', events:'Events', firmware:'Firmware', login:'Login' }
};
function applyLang(l) { const d = I18N[l] || I18N.es; document.querySelectorAll('[data-i18n]').forEach(function(el){ const k = el.getAttribute('data-i18n'); if (d[k]) el.textContent = d[k]; }); try { localStorage.setItem('sema_lang', l || 'es'); } catch (e) {} }
function toggleLang() { const cur = (localStorage.getItem('sema_lang') || 'es') === 'es' ? 'en' : 'es'; applyLang(cur); }
try { applyLang(localStorage.getItem('sema_lang') || 'es'); } catch (e) {}

function renderSensors(r) {
  const cat = r.catalog || [], ms = r.measurements || [];
  const healthyIds = new Set(cat.filter(c =>c.healthy).map(c => c.id)); const items = ms.filter(m => healthyIds.has(m.sensor_id) || m.sensor_id === 'DERIVED'); const el = document.getElementById('sensorCards'); if (!items.length) { el.innerHTML = '<div class="empty-state"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="1.5"><path d="M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z"/><circle cx="12" cy="12" r="3"/></svg><div class="empty-state-title" data-i18n="noSensors">Sin sensores conectados</div></div>'; return; } el.innerHTML = items.map(m => { const src = (m.sensor_id === 'DERIVED') ? 'derivado' : m.sensor_id; const qualityClass = (m.quality === 'VALID') ? 'valid' : (m.quality === 'INVALID' ? 'invalid' : 'stale'); return '<div class="sensor-card"><div class="sensor-card-header"><span class="sensor-card-label">' + measLabel(m.measurement) + '</span><span class="sensor-card-source">' + src + '</span></div><div class="sensor-card-value">' + fmtVal(m.value) + '<span class="sensor-card-unit">' + m.unit + '</span></div><span class="sensor-card-quality ' + qualityClass + '">' + (m.quality || '—') + '</span></div>'; }).join(''); } function loadForecast() { const el = document.getElementById('forecastList'); fetch('/api/v1/forecast').then(r => r.json()).then(d => { const preds = d.predictions || []; if (!preds.length) { el.innerHTML = '<div class="empty-state"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="1.5"><path d="M13 2L3 14h9l-1 8 10-12h9l1-8z"/></svg><div class="empty-state-title" data-i18n="noForecast">Aún no hay datos suficientes para predicción</div></div>'; return; } el.innerHTML = preds.map(p => { const hs = (p.horizons || []).map(hz => { const v = hz.available ? fmtVal(hz.value) : '—'; const c = hz.available ? Math.round(hz.confidence * 100) + '%' : '—'; return '<div class="forecast-row"><span class="forecast-time">+' + hz.hours + 'h</span><span class="forecast-value">' + v + '</span><span class="forecast-conf">' + c + '</span></div>'; }).join(''); return '<div class="forecast-card"><div class="forecast-card-header"><span class="forecast-card-title">' + measLabel(p.measurement) + '</span></div>' + hs + '</div>'; }).join(''); }).catch(() => { el.innerHTML = '<div class="empty-state"><svg fill="none" stroke stroke="currentColor" viewBox="0 0 24 24"-width="1.5"><path d="M13 2L3 14h9l-1 8 10-12h9l1-8z"/></svg><div class="empty-state-title" data-i18n="noForecast">Sin datos de predicción</div></div>'; }); } async function refresh() { try { const s = await (await fetch('/api/v1/status')).json(); const y = await (await fetch('/api/v1/system')).json(); document.getElementById('sysStatus').textContent = s.station || 'SEMA'; document.getElementById('uptime').textContent = fmtTime(s.uptime_s || 0); document.getElementById('freeHeap').textContent = (s.free_heap / 1024).toFixed(0) + ' KB'; document.getElementById('sensorCount').textContent = (s.sensors?.online || 0) + ' / ' + (s.sensors?.total || 0); const foot = document.getElementById('foot'); if (foot) foot.textContent = (s.name || 'SEMA') + ' — v' + (s.firmware || '—') + ' — ' + (y.board || '—'); } catch (e) { const foot = document.getElementById('foot'); if (foot) foot.textContent = 'Sin conexión'; } try { const r = await (await fetch('/api/v1/sensors')).json(); renderSensors(r); } catch (e) {} try { const d = await (await fetch('/api/v1/diagnostics')).json(); document.getElementById('mdnsStatus').textContent = d.mdns_started ? 'Activo' : 'Inactivo'; document.getElementById('healthStatus').textContent = d.health || '—'; document.getElementById('eventsCount').textContent = d.events?.length || 0; document.getElementById('fwVersion').textContent = d.firmware || '—'; } catch (e) {} } async function boot() { await refresh(); setInterval(refresh, 5000); loadForecast(); setInterval(loadForecast, 60000); } if (!window.SEMA_AUTH) { document.getElementById('mainNav').style.display = 'none'; document.getElementById('publicBar').style.display = 'flex'; } boot();</script></body></html>
)html";
  String html = kIndexHtml;
  html.replace("<script>", String("<script>window.SEMA_AUTH=") + (authed ? "true" : "false") + ";");
  html.replace("__MEAS_LABELS__",
               coreHooks().measurementLabelsJson
                   ? coreHooks().measurementLabelsJson()
                   : String("{}"));
  server_.send(200, "text/html", html);
}

namespace {
const char kBaseCss[] PROGMEM = R"html(
<style>
:root{--bg:#0F172A;--bg2:#111827;--card:#1B2336;--bd:#334155;--fg:#F8FAFC;--muted:#94A3B8;--acc:#22d3ee;--ok:#22c55e;--err:#f87171;--warn:#f59e0b;--on-acc:#062b33}
body.light{--bg:#F1F5F9;--bg2:#E2E8F0;--card:#FFFFFF;--bd:#CBD5E1;--fg:#0F172A;--muted:#475569;--acc:#0e7490;--ok:#16a34a;--err:#dc2626;--warn:#d97706;--on-acc:#ffffff}
*{box-sizing:border-box}body{margin:0;padding:1rem;background:var(--bg);color:var(--fg);font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;font-size:15px;line-height:1.5;transition:background .25s,color .25s}
.wrap{max-width:820px;margin:0 auto}
h2{font-size:1.05rem;margin:0 0 .6rem;font-weight:600}
section{background:var(--card);border:1px solid var(--bd);border-radius:10px;padding:1.1rem;margin:0 auto 1rem;max-width:760px;box-shadow:0 1px 3px rgba(0,0,0,.12)}
input,select{width:100%;padding:.55rem .6rem;margin:.3rem 0;background:var(--bg);color:var(--fg);border:1px solid var(--bd);border-radius:7px;font-size:.9rem;font-family:inherit}
input:focus,select:focus{outline:none;border-color:var(--acc)}
:focus-visible{outline:2px solid var(--acc);outline-offset:2px}
button{background:var(--acc);color:var(--on-acc);border:0;padding:.55rem 1rem;border-radius:7px;cursor:pointer;margin:.3rem .3rem 0 0;font-size:.88rem;font-weight:600;font-family:inherit}
button:hover{opacity:.92}
button.sec{background:var(--bg2);color:var(--fg);border:1px solid var(--bd)}
button.theme{background:transparent;border:1px solid var(--bd);font-size:1rem;color:var(--fg)}
.muted{color:var(--muted);font-size:.8rem}
a{color:var(--acc);text-decoration:none}
.nav{display:flex;align-items:center;justify-content:center;gap:.5rem;padding:.55rem 1rem;margin-bottom:1.2rem;border:1px solid var(--bd);border-radius:12px;background:var(--card);box-shadow:0 1px 3px rgba(0,0,0,.12);flex-wrap:wrap}
.nav-links{display:flex;gap:.25rem;flex-wrap:wrap;justify-content:center}
.nav a{color:var(--muted);text-decoration:none;padding:.3rem .6rem;border-radius:7px;font-size:.9rem}
.nav a:hover{color:var(--fg);background:var(--bg2)}
.nav a.on{color:var(--on-acc);background:var(--acc)}
.nav .out{color:var(--err)}
.nav-right{margin-left:auto;display:flex;gap:.4rem;align-items:center}
.switch{position:relative;display:inline-block;width:38px;height:21px;vertical-align:middle}
.switch input{opacity:0;width:0;height:0}
.switch .sl{position:absolute;inset:0;background:var(--bd);border-radius:21px;cursor:pointer;transition:.2s}
.switch .sl:before{content:'';position:absolute;width:15px;height:15px;left:3px;top:3px;background:#fff;border-radius:50%;transition:.2s}
.switch input:checked+.sl{background:var(--ok)}
.switch input:checked+.sl:before{transform:translateX(17px)}
.q{display:inline-block;width:16px;height:16px;border:1px solid var(--bd);border-radius:50%;text-align:center;line-height:14px;font-size:.68rem;color:var(--muted);cursor:help;margin-left:.25rem;font-style:normal}
.row{display:grid;grid-template-columns:1fr 1fr;gap:.6rem}
.eye{width:auto;padding:.45rem .7rem;margin:.3rem 0;background:var(--bg2);border:1px solid var(--bd);border-radius:6px;cursor:pointer;font-size:1rem;color:var(--fg)}
details{margin:.4rem 0;border:1px solid var(--bd);border-radius:6px;padding:.4rem .6rem}
summary{cursor:pointer;color:var(--acc);font-size:.82rem;padding:.2rem 0}
table{width:100%;border-collapse:collapse;font-size:.86rem;margin:.3rem 0}
th,td{padding:.45rem .6rem;text-align:left;border-bottom:1px solid var(--bd);vertical-align:top}
th{color:var(--muted);font-weight:600;font-size:.72rem;text-transform:uppercase;letter-spacing:.03em}
tbody tr:hover td{background:var(--bg2)}
.ui-modal{position:fixed;inset:0;background:rgba(0,0,0,.55);backdrop-filter:blur(3px);display:none;align-items:center;justify-content:center;z-index:99}
.ui-modal.open{display:flex}
.ui-modal-box{background:var(--bg);border:1px solid var(--bd);border-radius:14px;max-width:420px;width:90%;padding:1.3rem;box-shadow:0 12px 40px rgba(0,0,0,.5);animation:pop .18s ease}
.ui-modal-box h3{margin:0 0 .6rem;font-size:1.05rem}
.ui-modal-box p{color:var(--muted);margin:.2rem 0 1rem;font-size:.9rem}
.ui-modal-btns{display:flex;gap:.5rem;justify-content:flex-end}
.ui-modal-btns button{width:auto;margin:0}
.ui-modal-btns button.sec{background:var(--bg2);color:var(--fg)}
.cat-item{display:flex;justify-content:space-between;align-items:center;gap:.5rem;padding:.5rem .6rem;border-bottom:1px solid var(--bd);font-size:.9rem}
.cat-item:last-child{border-bottom:0}
code{background:var(--bg2);padding:.1rem .4rem;border-radius:4px;font-size:.85em;color:var(--fg);font-family:ui-monospace,"SF Mono","Cascadia Mono",Consolas,monospace}
pre{background:var(--bg2);border:1px solid var(--bd);border-radius:8px;padding:.7rem;overflow-x:auto;font-size:.78rem;font-family:ui-monospace,"SF Mono","Cascadia Mono",Consolas,monospace}
select option:disabled{color:#64748b;background:#1e293b;font-style:italic}
button{transition:opacity .15s,transform .15s}
button:active{transform:scale(.97)}
section{transition:box-shadow .2s,background .25s,border-color .25s}
section:hover{box-shadow:0 3px 10px rgba(0,0,0,.18)}
input,select{transition:border-color .15s,box-shadow .15s}
input:focus,select:focus{box-shadow:0 0 0 3px rgba(34,211,238,.25)}
body.light input{background:#fff;color:#0F172A}
body.light code{background:#E2E8F0}
@media(max-width:640px){.row{grid-template-columns:1fr}}
</style>
)html";

const char kNav[] PROGMEM = R"html(
<nav class="nav" aria-label="Navegación principal">
<div class="nav-links">
<a href="/">📊 <span data-i18n="dashboard">Dashboard</span></a>
<a href="/sensors">🌡️ <span data-i18n="sensors">Sensores</span></a>
<a href="/events">🔔 <span data-i18n="events">Eventos</span></a>
<a href="/config/network">🌐 <span data-i18n="network">Red</span></a>
<a href="/config/sensors">🔌 <span data-i18n="config">Config</span></a>
<a href="/config/security">🔐 <span data-i18n="security">Seguridad</span></a>
<a href="/config/wind">🧭 <span data-i18n="wind">Veleta</span></a>
<a href="/config/system">⚙️ <span data-i18n="system">Sistema</span></a>
</div>
<div class="nav-right">
<button class="theme" onclick="toggleLang()" aria-label="Cambiar idioma" title="Idioma / Language">🌐</button>
<button class="theme" onclick="toggleTheme()" aria-label="Cambiar tema" title="Cambiar tema">🌓</button>
<a href="/logout" class="out"><span data-i18n="logout">Salir</span></a>
</div>
</nav>
)html";

const char kThemeJs[] PROGMEM = R"html(
<script>
function toggleTheme(){document.body.classList.toggle('light');try{localStorage.setItem('sema_theme',document.body.classList.contains('light')?'light':'dark')}catch(e){}}
try{if(localStorage.getItem('sema_theme')==='light')document.body.classList.add('light')}catch(e){}
</script>
)html";

const char kI18nJs[] PROGMEM = R"html(
<script>
const I18N={
 es:{dashboard:'Dashboard',sensors:'Sensores',events:'Eventos',network:'Red',config:'Config',security:'Seguridad',wind:'Veleta',system:'Sistema',measurements:'Mediciones',events_title:'Eventos y alarmas',network_title:'Red (WiFi)',security_title:'Seguridad',api_keys:'Claves API',system_title:'Sistema',ntp_title:'NTP y zona horaria',general_title:'General',storage_title:'Almacenamiento (microSD)',ota_title:'Actualización (OTA)',actions:'Acciones',wind_title:'Veleta',sensors_config:'Configuración de sensores',pins_buses:'Pines de buses',io_title:'Expansores y salidas',save:'Guardar',add:'Añadir',close:'Cerrar',add_card:'Añadir tarjeta',wind_calib:'Calibración de la veleta',login_title:'Login',station_title:'Estación',logout:'Salir',scan:'Buscar redes',edit_layout:'Editar layout',save_layout:'Guardar layout',save_sensors:'Guardar sensores',save_wifi:'Guardar WiFi',save_mdns:'Guardar mDNS',check_update:'Comprobar actualización',upload_fw:'Subir firmware',restart:'Reiniciar',csv_history:'CSV histórico',login:'Login',pins_locked_ap:'Conectate al AP para editar pines',pins_fixed_pcb:'Pines fijos (PCB)'},
 en:{dashboard:'Dashboard',sensors:'Sensors',events:'Events',network:'Network',config:'Config',security:'Security',wind:'Wind vane',system:'System',measurements:'Measurements',events_title:'Events and alarms',network_title:'Network (WiFi)',security_title:'Security',api_keys:'API keys',system_title:'System',ntp_title:'NTP and timezone',general_title:'General',storage_title:'Storage (microSD)',ota_title:'Update (OTA)',actions:'Actions',wind_title:'Wind vane',sensors_config:'Sensor configuration',pins_buses:'Bus pins',io_title:'Expanders and outputs',save:'Save',add:'Add',close:'Close',add_card:'Add card',wind_calib:'Wind vane calibration',login_title:'Login',station_title:'Station',logout:'Log out',scan:'Scan',edit_layout:'Edit layout',save_layout:'Save layout',save_sensors:'Save sensors',save_wifi:'Save WiFi',save_mdns:'Save mDNS',check_update:'Check update',upload_fw:'Upload firmware',restart:'Restart',csv_history:'CSV history',login:'Login',pins_locked_ap:'Connect to the AP to edit pins',pins_fixed_pcb:'Fixed pins (PCB)'}
};
function applyLang(l){const d=I18N[l]||I18N.es;document.querySelectorAll('[data-i18n]').forEach(el=>{const k=el.getAttribute('data-i18n');if(d[k])el.textContent=d[k]});document.documentElement.lang=l||'es';try{localStorage.setItem('sema_lang',l||'es')}catch(e){}}
function toggleLang(){const cur=((localStorage.getItem('sema_lang')||'es')==='es')?'en':'es';applyLang(cur)}
function uiModal(title,msg,buttons){
  let m=document.getElementById('uiModal');
  if(!m){m=document.createElement('div');m.id='uiModal';m.className='ui-modal';document.body.appendChild(m)}
  m.innerHTML='<div class="ui-modal-box"><h3>'+title+'</h3><p>'+msg+'</p><div class="ui-modal-btns"></div></div>';
  const box=m.querySelector('.ui-modal-btns');
  (buttons||[{t:'Aceptar',ok:true}]).forEach(b=>{
    const btn=document.createElement('button');
    btn.textContent=b.t;
    if(b.sec)btn.className='sec';
    btn.onclick=()=>{m.classList.remove('open');if(typeof b.ok==='function')b.ok()};
    box.appendChild(btn);
  });
  m.classList.add('open');
}
function uiAlert(msg){uiModal('SEMA',msg,[{t:'Aceptar',ok:null,sec:true}])}
function uiConfirm(msg,onOk){uiModal('SEMA',msg,[{t:'Cancelar',ok:null,sec:true},{t:'Aceptar',ok:onOk}])}
document.addEventListener('DOMContentLoaded',function(){let l='es';try{l=localStorage.getItem('sema_lang')||'es'}catch(e){}applyLang(l)});
</script>
)html";

void serveAuthedPage(WebServer& srv, bool authed, const String& body) {
  if (!authed) {
    srv.send(200, "text/html", kLoginHtml);
    return;
  }
  String html = String("<!DOCTYPE html><html lang=\"es\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\"><title>SEMA</title>") +
                String(kBaseCss) + "</head><body>" + String(kNav) + String(kThemeJs) + String(kI18nJs) +
                "<div class=\"wrap\">" + body + "</div></body></html>";
  srv.send(200, "text/html", html);
}
}  // namespace

void HttpServer::onSensorsViewPage() {
  const bool authed = webAuthed();
  String body = R"html(
<section><h2 data-i18n="sensors">Sensores</h2>
<p class="muted">Estado en vivo de los sensores y sus mediciones (se actualiza cada 5 s).</p>
<div id="list" class="muted">Cargando…</div>
<button onclick="refresh()">🔄 Actualizar</button></section>
<script>
async function refresh(){
  try{
    const r=await(await fetch('/api/v1/sensors')).json();
    const cat=r.catalog||[], ms=r.measurements||[];
    let h='<table><thead><tr><th>Sensor</th><th>Modelo</th><th>Bus</th><th>Salud</th></tr></thead><tbody>';
    for(const s of cat){
      h+='<tr><td>'+s.id+'</td><td>'+s.model+'</td><td>'+s.interface+'</td><td>'+(s.healthy?'✅':'⚠️')+'</td></tr>';
    }
    h+='</tbody></table>';
    if(!cat.length)h+='<p class="muted">Sin sensores activos</p>';
    h+='<h3 data-i18n="measurements">Mediciones</h3><table><thead><tr><th>Sensor</th><th>Magnitud</th><th>Valor</th><th>Unidad</th></tr></thead><tbody>';
    for(const m of ms){
      h+='<tr><td>'+m.sensor_id+'</td><td>'+m.measurement+'</td><td>'+Number(m.value).toFixed(2)+'</td><td>'+m.unit+'</td></tr>';
    }
    h+='</tbody></table>';
    if(!ms.length)h+='<p class="muted">Sin mediciones</p>';
    document.getElementById('list').innerHTML=h;
  }catch(e){document.getElementById('list').innerHTML='<p class="muted">Error al cargar</p>'}
}
refresh();setInterval(refresh,5000);
</script>
)html";
  body.replace("__SENSOR_CATALOG__",
                  coreHooks().sensorCatalogJson
                      ? coreHooks().sensorCatalogJson()
                      : String("[]"));
  serveAuthedPage(server_, authed, body);
}

void HttpServer::onEventsPage() {
  const bool authed = webAuthed();
  String body = R"html(
<section><h2 data-i18n="events_title">Eventos y alarmas</h2>
<p class="muted">Últimos eventos del sistema (se actualiza cada 5 s).</p>
<div id="list" class="muted">Cargando…</div>
<button onclick="refresh()">🔄 Actualizar</button></section>
<script>
async function refresh(){
  try{
    const r=await(await fetch('/api/v1/events')).json();
    const ev=r.events||[];
    let h='<table><thead><tr><th>Hora</th><th>Origen</th><th>Tipo</th><th>Severidad</th><th>Regla</th><th>Valor</th></tr></thead><tbody>';
    for(const e of ev){
      const d=new Date(e.ts).toLocaleString();
      h+='<tr><td>'+d+'</td><td>'+(e.source||'')+'</td><td>'+(e.type||'')+'</td><td>'+(e.severity||'')+'</td><td>'+(e.rule||'')+'</td><td>'+(e.value!==undefined?e.value:'')+'</td></tr>';
    }
    h+='</tbody></table>';
    if(!ev.length)h+='<p class="muted">Sin eventos</p>';
    document.getElementById('list').innerHTML=h;
  }catch(e){document.getElementById('list').innerHTML='<p class="muted">Error al cargar</p>'}
}
refresh();setInterval(refresh,5000);
</script>
)html";
  body.replace("__SENSOR_CATALOG__",
                  coreHooks().sensorCatalogJson
                      ? coreHooks().sensorCatalogJson()
                      : String("[]"));
  serveAuthedPage(server_, authed, body);
}

void HttpServer::onNetworkPage() {
  const bool authed = webAuthed();
  String body = R"html(
<section><h2 data-i18n="network_title">Red (WiFi)</h2>
<button class="sec" onclick="scanWifi()">🔍 <span data-i18n="scan">Buscar redes</span></button><div id="wifiList"></div>
<form onsubmit="saveWifi();return false;">
<select id="cfg_mode"><option value="STA">Estación (conectarse a un router)</option><option value="AP">Punto de acceso (AP propio)</option></select>
<input id="cfg_ssid" placeholder="WiFi SSID">
<div class="row">
<input id="cfg_pass" type="password" placeholder="WiFi contraseña" style="flex:1">
<button type="button" class="eye" onclick="togglePass()" title="Ver/ocultar contraseña">👁️</button>
</div>
<details class="muted"><summary>Configuración avanzada (IP estática)</summary>
<div class="row">
<input id="cfg_ip" placeholder="IP (ej. 192.168.1.50)">
<input id="cfg_gateway" placeholder="Gateway (ej. 192.168.1.1)">
<input id="cfg_subnet" placeholder="Máscara (ej. 255.255.255.0)">
<input id="cfg_dns" placeholder="DNS (ej. 8.8.8.8)">
</div>
</details>
<button type="submit">Guardar WiFi (reinicia)</button>
</form></section>
<section><h2>mDNS</h2>
<form onsubmit="saveMdns();return false;">
<input id="cfg_host" placeholder="Hostname (mDNS)">
<label class="switch"><input type="checkbox" id="cfg_mdns"><span class="sl"></span></label>
<label class="muted">Habilitar mDNS (http://hostname.local)</label>
<button type="button" class="sec" onclick="openMdns()">🔗 Abrir http://&lt;hostname&gt;.local</button>
<button type="submit">Guardar mDNS</button>
</form></section>
<script>
function togglePass(){const p=document.getElementById('cfg_pass');p.type=p.type==='password'?'text':'password'}
async function loadNet(){try{const r=await(await fetch('/api/v1/config')).json();document.getElementById('cfg_mode').value=r.network?r.network.mode:'STA';document.getElementById('cfg_ssid').value=r.network?r.network.ssid:'';document.getElementById('cfg_pass').value=r.network?r.network.password:'';document.getElementById('cfg_host').value=r.network?r.network.hostname:'';document.getElementById('cfg_mdns').checked=!!(r.network&&r.network.mdns);document.getElementById('cfg_ip').value=r.network?r.network.ip:'';document.getElementById('cfg_gateway').value=r.network?r.network.gateway:'';document.getElementById('cfg_subnet').value=r.network?r.network.subnet:'';document.getElementById('cfg_dns').value=r.network?r.network.dns:''}catch(e){}}
function openMdns(){const h=document.getElementById('cfg_host').value.trim();if(h)window.open('http://'+h+'.local','_blank');else uiAlert('Poné un hostname primero')}
async function saveWifi(){const b={mode:document.getElementById('cfg_mode').value,ssid:document.getElementById('cfg_ssid').value,password:document.getElementById('cfg_pass').value,ip:document.getElementById('cfg_ip').value,gateway:document.getElementById('cfg_gateway').value,subnet:document.getElementById('cfg_subnet').value,dns:document.getElementById('cfg_dns').value};try{const r=await fetch('/api/v1/config/network',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});uiAlert(r.ok?'Guardado (reiniciando…)':'Error')}catch(e){uiAlert('Error de red')}}
async function saveMdns(){const b={hostname:document.getElementById('cfg_host').value,mdns:document.getElementById('cfg_mdns').checked};try{const r=await fetch('/api/v1/config/network',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});uiAlert(r.ok?'Guardado':'Error')}catch(e){uiAlert('Error de red')}}
async function scanWifi(){document.getElementById('wifiList').innerHTML='<p class="muted">Escaneando…</p>';try{const r=await(await fetch('/api/v1/wifi/scan')).json();const n=(r.networks||[]).sort((a,b)=>b.rssi-a.rssi);if(!n.length){document.getElementById('wifiList').innerHTML='<p class="muted">Sin redes</p>';return}let h='';for(const x of n)h+='<div class="cat-item"><span>'+x.ssid+' <span class="muted">('+x.rssi+' dBm)</span></span><button data-ssid="'+x.ssid+'" onclick="pickSsid(this)">Usar</button></div>';document.getElementById('wifiList').innerHTML=h}catch(e){document.getElementById('wifiList').innerHTML='<p class="muted">Error al escanear</p>'}}
function pickSsid(b){document.getElementById('cfg_ssid').value=b.getAttribute('data-ssid');document.getElementById('cfg_pass').focus()}
loadNet();
</script>
)html";
  body.replace("__SENSOR_CATALOG__",
                  coreHooks().sensorCatalogJson
                      ? coreHooks().sensorCatalogJson()
                      : String("[]"));
  serveAuthedPage(server_, authed, body);
}

void HttpServer::onSecurityPage() {
  const bool authed = webAuthed();
  String body = R"html(
<section><h2 data-i18n="station_title">Estación</h2>
<form onsubmit="saveStation();return false;">
<input id="cfg_name" placeholder="Nombre de la estación">
<button type="submit">Guardar</button>
</form></section>
<section><h2 data-i18n="login_title">Login (usuario/contraseña)</h2>
<form onsubmit="saveLogin();return false;">
<input id="cfg_user" placeholder="Usuario (vacío = admin)">
<input id="cfg_loginpass" type="password" placeholder="Contraseña (vacío = sin login)">
<button type="submit">Guardar login</button>
</form></section>
<section><h2 data-i18n="api_keys">Claves API</h2>
<div class="muted">Claves adicionales con nombre (revocables).</div>
<div class="row"><input id="keyname" placeholder="Nombre (ej. Cliente 1)"><button class="sec" onclick="genKey()">➕ Generar</button></div>
<div id="keyList"></div>
<input id="cfg_apikey" type="password" placeholder="API key principal">
<input id="cfg_serverkey" type="password" placeholder="Server key (Central)">
<button onclick="saveKeys()">Guardar claves</button>
</section>
<script>
var cfg={};
async function loadSec(){try{const r=await(await fetch('/api/v1/config')).json();cfg=r;document.getElementById('cfg_name').value=r.station?r.station.name:'';document.getElementById('cfg_user').value=r.security?r.security.username:'';document.getElementById('cfg_loginpass').value=r.security?r.security.password:'';document.getElementById('cfg_apikey').value=r.security?r.security.api_key:'';document.getElementById('cfg_serverkey').value=r.security?r.security.server_key:'';renderKeys()}catch(e){}}
function renderKeys(){let h='';try{const k=JSON.parse(cfg.security.extra_keys||'{}');for(const n in k)h+='<div class="cat-item"><span>'+n+' <span class="muted">'+k[n]+'</span></span><button class="sec" onclick="revokeKey(this)" data-n="'+n+'">🗑️</button></div>'}catch(e){}document.getElementById('keyList').innerHTML=h||'<p class="muted">Sin claves adicionales</p>'}
async function genKey(){const n=document.getElementById('keyname').value.trim();if(!n)return uiAlert('Poné un nombre');try{const r=await(await fetch('/api/v1/security/keys',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'generate',name:n})})).json();if(r.ok){uiAlert('Clave generada: '+r.key);loadSec()}else uiAlert('Error')}catch(e){uiAlert('Error de red')}}
async function revokeKey(b){const n=b.getAttribute('data-n');try{const r=await(await fetch('/api/v1/security/keys',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'revoke',name:n})})).json();if(r.ok){loadSec()}else uiAlert('Error')}catch(e){uiAlert('Error de red')}}
async function saveStation(){cfg.station=cfg.station||{};cfg.station.name=document.getElementById('cfg_name').value;await save()}
async function saveLogin(){cfg.security=cfg.security||{};cfg.security.username=document.getElementById('cfg_user').value;cfg.security.password=document.getElementById('cfg_loginpass').value;await save()}
async function saveKeys(){cfg.security=cfg.security||{};cfg.security.api_key=document.getElementById('cfg_apikey').value;cfg.security.server_key=document.getElementById('cfg_serverkey').value;await save()}
async function save(){try{const r=await fetch('/api/v1/config',{method:'PUT',headers:{'Content-Type':'application/json'},body:JSON.stringify(cfg)});uiAlert(r.ok?'Guardado':'Error')}catch(e){uiAlert('Error de red')}}
loadSec();
</script>
)html";
  body.replace("__SENSOR_CATALOG__",
                  coreHooks().sensorCatalogJson
                      ? coreHooks().sensorCatalogJson()
                      : String("[]"));
  serveAuthedPage(server_, authed, body);
}

void HttpServer::onSystemPage() {
  const bool authed = webAuthed();
  String body = R"html(
<section><h2 data-i18n="system_title">Sistema</h2>
<div id="status" class="muted">Cargando…</div>
<pre id="sysinfo" class="muted"></pre></section>
<section><h2 data-i18n="ntp_title">NTP y zona horaria</h2>
<form onsubmit="saveNtp();return false;">
<label class="muted">Zona horaria</label>
<select id="cfg_timezone">
<option value="UTC">UTC (0)</option>
<option value="America/Argentina/Buenos_Aires">Buenos Aires (-3)</option>
<option value="America/Sao_Paulo">Sao Paulo (-3)</option>
<option value="America/Santiago">Santiago (-4/-3)</option>
<option value="America/Bogota">Bogotá (-5)</option>
<option value="America/Mexico_City">Ciudad de México (-6)</option>
<option value="America/New_York">Nueva York (-5/-4)</option>
<option value="America/Los_Angeles">Los Ángeles (-8/-7)</option>
<option value="Europe/Madrid">Madrid (+1/+2)</option>
<option value="Europe/London">Londres (0/+1)</option>
<option value="Europe/Berlin">Berlín (+1/+2)</option>
<option value="Asia/Tokyo">Tokio (+9)</option>
<option value="Australia/Sydney">Sídney (+10/+11)</option>
</select>
<label class="muted">Servidor NTP</label>
<select id="cfg_ntp">
<option value="pool.ntp.org">pool.ntp.org (mundial)</option>
<option value="time.google.com">time.google.com</option>
<option value="time.nist.gov">time.nist.gov</option>
<option value="time.windows.com">time.windows.com</option>
<option value="0.south-america.pool.ntp.org">Sudamérica</option>
<option value="__custom__">Personalizado…</option>
</select>
<input id="cfg_ntp_custom" placeholder="Servidor NTP propio">
<button type="submit">Guardar NTP</button>
</form></section>
<section><h2 data-i18n="general_title">General</h2>
<form onsubmit="saveGeneral();return false;">
<label class="muted">Unidades de medida</label>
<select id="cfg_units">
<option value="metric">Métrico (°C, m/s, mm, hPa)</option>
<option value="imperial">Imperial (°F, mph, in)</option>
</select>
<label class="muted">Idioma</label>
<select id="cfg_lang">
<option value="es">Español</option>
<option value="en">English</option>
</select>
<button type="submit">Guardar general</button>
</form></section>
<section><h2 data-i18n="storage_title">Almacenamiento (microSD)</h2>
<p class="muted">La microSD (SPI) guarda el histórico para las gráficas. Si está deshabilitada o no se detecta, las gráficas no muestran nada (no se usa memoria interna).</p>
<form onsubmit="saveStorage();return false;">
<label class="switch"><input type="checkbox" id="cfg_sd"><span class="sl"></span></label>
<label class="muted">Usar microSD para el histórico</label>
<p class="muted">El chip-select (CS) se configura en "Pines de buses" (Configuración de sensores).</p>
<button type="submit">Guardar</button>
</form></section>
<section><h2 data-i18n="ota_title">Actualización (OTA)</h2>
<div style="text-align:center;margin:.4rem 0 1rem"><button onclick="checkUpdate()">🔎 Comprobar actualización</button></div>
<div id="upd" class="muted" style="text-align:center;margin-bottom:1rem"></div>
<input type="file" id="fwfile" accept=".bin">
<div id="otaBar" style="display:none;background:#21262d;border-radius:6px;height:16px;margin:.5rem 0;overflow:hidden"><div id="otaFill" style="width:0%;height:100%;background:#1f6feb"></div></div>
<div id="otaMsg" class="muted"></div>
<button onclick="doOta()">⬆️ Subir firmware</button></section>
<section><h2 data-i18n="actions">Acciones</h2>
<button onclick="location.href='/api/v1/history?limit=3000&format=csv'">⬇️ <span data-i18n="csv_history">CSV histórico</span></button>
<button class="sec" onclick="doRestart()">🔄 <span data-i18n="restart">Reiniciar</span></button></section>
<script>
function setNtp(v){const s=document.getElementById('cfg_ntp');const opts=[...s.options].map(o=>o.value);if(opts.includes(v)){s.value=v;document.getElementById('cfg_ntp_custom').value=''}else{s.value='__custom__';document.getElementById('cfg_ntp_custom').value=v}}
function getNtp(){const s=document.getElementById('cfg_ntp');return s.value==='__custom__'?document.getElementById('cfg_ntp_custom').value.trim():s.value}
let reservedPins=new Set();
function pinSel(cur){let h='<option value="0">— sin asignar —</option>';for(let p=1;p<=39;p++){if(reservedPins.has(p)&&p!==cur)continue;h+='<option value="'+p+'"'+(p===cur?' selected':'')+'>GPIO '+p+'</option>'}return h}
async function load(){try{const s=await(await fetch('/api/v1/status')).json();document.getElementById('status').textContent=s.name+' — v'+s.firmware;const y=await(await fetch('/api/v1/system')).json();reservedPins=new Set(y.reserved_pins||[]);const rr=['UNKNOWN','POWERON','EXTERNAL','SOFTWARE','PANIC','INT_WDT','TASK_WDT','WDT','DEEPSLEEP','BROWNOUT','SDIO'];document.getElementById('sysinfo').textContent='Board: '+y.board+'\nFlash: '+y.flash_mb+' MB\nFirmware: '+y.firmware_file+'\nTemp chip (aprox): '+(y.esp_temp!==undefined?Number(y.esp_temp).toFixed(1)+' °C':'—')+'\nReinicios: '+(y.restart_count||0)+'\nReset: '+(rr[y.reset_reason]||('#'+y.reset_reason))+'\nWiFi: '+(y.wifi_ssid||'—')+' · '+(y.wifi_ip||'—')+'\nmDNS: '+(y.wifi_mdns?(y.wifi_host||'')+'.local':'deshabilitado');const c=await(await fetch('/api/v1/config')).json();const tz=c.system?c.system.timezone:'';const tzs=[...document.getElementById('cfg_timezone').options].map(o=>o.value);if(tzs.includes(tz))document.getElementById('cfg_timezone').value=tz;setNtp(c.system?c.system.ntp_server:'');if(c.system&&c.system.units)document.getElementById('cfg_units').value=c.system.units;if(c.system&&c.system.lang)document.getElementById('cfg_lang').value=c.system.lang;if(c.storage){document.getElementById('cfg_sd').checked=!!c.storage.sd_enabled}}catch(e){}}
async function saveNtp(){try{const r=await fetch('/api/v1/config/system',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({timezone:document.getElementById('cfg_timezone').value,ntp_server:getNtp()})});uiAlert(r.ok?'Guardado':'Error')}catch(e){uiAlert('Error de red')}}
async function saveGeneral(){const lang=document.getElementById('cfg_lang').value;try{const r=await fetch('/api/v1/config/system',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({units:document.getElementById('cfg_units').value,lang:lang})});applyLang(lang);uiAlert(r.ok?'Guardado':'Error')}catch(e){uiAlert('Error de red')}}
async function saveStorage(){try{const r=await fetch('/api/v1/config/system',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({sd_enabled:document.getElementById('cfg_sd').checked})});uiAlert(r.ok?'Guardado (reiniciá para aplicar)':'Error')}catch(e){uiAlert('Error de red')}}
async function checkUpdate(){document.getElementById('upd').textContent='Comprobando…';try{const r=await(await fetch('/api/v1/update/check')).json();if(r.update){document.getElementById('upd').innerHTML='Hay una nueva versión: <b>'+r.latest+'</b> (actual '+r.current+'). <a href="'+(r.url||'https://github.com/AlessandroKlein/SEMA/releases')+'" target="_blank">Ver release</a>'}else if(r.latest){document.getElementById('upd').textContent='Estás al día (v'+r.current+')'}else{document.getElementById('upd').textContent='No se pudo consultar GitHub'}}catch(e){document.getElementById('upd').textContent='Error al comprobar'}}
function doOta(){const f=document.getElementById('fwfile').files[0];if(!f)return uiAlert('Elegí un archivo .bin');uiConfirm('¿Actualizar con '+f.name+'?',()=>{const bar=document.getElementById('otaBar'),fill=document.getElementById('otaFill'),msg=document.getElementById('otaMsg');bar.style.display='block';msg.textContent='Subiendo…';const fd=new FormData();fd.append('firmware',f);const xhr=new XMLHttpRequest();xhr.open('POST','/api/v1/ota');xhr.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);fill.style.width=p+'%';msg.textContent='Subiendo '+p+'%'}};xhr.onload=()=>{fill.style.width='100%';msg.textContent='Flasheado. Reiniciando…';setTimeout(()=>location.href='/',12000)};xhr.onerror=()=>{msg.textContent='Error al subir'};xhr.send(fd)})}
async function doRestart(){uiConfirm('¿Reiniciar?',async()=>{try{await fetch('/api/v1/restart',{method:'POST'});uiAlert('Reiniciando…')}catch(e){}})}
load();
</script>
)html";
  body.replace("__SENSOR_CATALOG__",
                  coreHooks().sensorCatalogJson
                      ? coreHooks().sensorCatalogJson()
                      : String("[]"));
  serveAuthedPage(server_, authed, body);
}

void HttpServer::onWindPage() {
  const bool authed = webAuthed();
  String body = R"html(
<section><h2 data-i18n="wind_calib">Calibración de la veleta (WH-SP-WD)</h2>
<p class="muted">Ingresá los valores de las 8 resistencias en el orden del datasheet (empezando por N) y el pull-up. Las 16 posiciones (8 directas + 8 en paralelo) se calculan automáticamente.</p>
<div class="row" id="windInputs"></div>
<div style="max-width:280px"><label class="muted">Resistencia pull-up (Ω)</label><input id="wrp" type="number" step="1" value="10000"></div>
<button onclick="saveWind()">Guardar resistencias</button>
<button class="sec" onclick="calibrateNorth()">🧭 Calibrar norte</button>
</section>
<script>
const DIRS=['N','NE','E','SE','S','SO','O','NO'];
function renderWind(){const c=document.getElementById('windInputs');DIRS.forEach((d,i)=>{const b=document.createElement('div');b.innerHTML='<label class="muted">R'+(i+1)+' — '+d+' (Ω)</label><input id="wr'+i+'" type="number" step="1" value="0">';c.appendChild(b)})}
async function loadWind(){try{const r=await(await fetch('/api/v1/config')).json();document.getElementById('wrp').value=r.system&&r.system.wind_rpull?r.system.wind_rpull:10000;const wr=(r.system&&r.system.wind_resistors)||[];DIRS.forEach((d,i)=>{const e=document.getElementById('wr'+i);if(e)e.value=wr[i]!==undefined?wr[i]:0})}catch(e){}}
async function saveWind(){const resistors=DIRS.map((d,i)=>parseFloat(document.getElementById('wr'+i).value)||0);const rpull=parseFloat(document.getElementById('wrp').value)||10000;try{const resp=await fetch('/api/v1/wind/resistors',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({rpull:rpull,resistors:resistors})});uiAlert(resp.ok?'Resistencias guardadas':'Error')}catch(e){uiAlert('Error de red')}}
async function calibrateNorth(){try{const resp=await fetch('/api/v1/wind/north',{method:'POST'});uiAlert(resp.ok?'Norte calibrado':'Error')}catch(e){uiAlert('Error de red')}}
renderWind();loadWind();
</script>
)html";
  body.replace("__SENSOR_CATALOG__",
                  coreHooks().sensorCatalogJson
                      ? coreHooks().sensorCatalogJson()
                      : String("[]"));
  serveAuthedPage(server_, authed, body);
}

void HttpServer::onSensorsPage() {
  const bool authed = webAuthed();
  String body = R"html(
<p id="pinLockNote" class="muted" style="display:none"></p>
<section><h2 data-i18n="sensors_config">Configuración de sensores</h2>
<p class="muted">Marcá los sensores que tenés conectados y asigná los pines. Guardar aplica y reinicia los sensores.</p>
<div id="sensorList" class="muted">Cargando…</div>
<button onclick="save()">💾 Guardar sensores</button></section>
<section><h2 data-i18n="pins_buses">Pines de buses</h2>
<div id="pinInfo" class="muted">Cargando…</div>
<button onclick="saveBuses()">💾 Guardar pines</button></section>
<section><h2 data-i18n="io_title">Expansores y salidas</h2>
<p class="muted">Registro de desplazamiento (74HC595/74HC165) y salidas GPIO (nativas o por MCP23017).</p>
<div id="ioList" class="muted">Cargando…</div>
<button onclick="saveIo()">💾 Guardar expansores/salidas</button></section>
<script>
const TYPES=__SENSOR_CATALOG__;
let cfg={};
let shiftEnabled=false;
let mcpEnabled=false;
let pcaEnabled=false;
let pcfEnabled=false;
let sc16Enabled=false;
let sc18Enabled=false;
let tcaEnabled=false;
let adsEnabled=false;
let reservedPins=new Set();
let pinsLocked=false;
let pinsFromFile=false;
async function load(){try{const r=await(await fetch('/api/v1/config')).json();cfg=r;try{const y=await(await fetch('/api/v1/system')).json();shiftEnabled=!!y.shift_enabled;mcpEnabled=!!y.mcp23s17_enabled;pcaEnabled=!!y.pca9685_enabled;pcfEnabled=!!y.pcf8574_enabled;sc16Enabled=!!y.sc16is752_enabled;sc18Enabled=!!y.sc18is602b_enabled;tcaEnabled=!!y.tca9548a_enabled;adsEnabled=!!y.ads1115_enabled;reservedPins=new Set(y.reserved_pins||[]);pinsFromFile=!!y.pins_from_file;pinsLocked=pinsFromFile||!y.ap_mode}catch(e){}render();loadPins(r);renderIo()}catch(e){document.getElementById('sensorList').innerHTML='<p class="muted">Error al cargar</p>'}}
function usedPins(){
  const s=new Set();
  // Solo pines "únicos" (punto a punto): PIN analógico/pulsos y RX/TX de UART.
  // SDA/SCL (I²C) y MOSI/MISO/SCK (SPI) son buses compartidos, no se cuentan.
  (cfg.sensors||[]).forEach(x=>{[x.pin,x.rx,x.tx].forEach(p=>{if(p)s.add(p)})});
  if(cfg.mcp23s17_cs)s.add(cfg.mcp23s17_cs);
  (cfg.spi_expanders||[]).forEach(x=>{if(x.cs)s.add(x.cs)});
  // Pines del MCP23S17 configurados como entrada/salida quedan reservados (no como CS de otros chips).
  (cfg.mcp23s17_pins||[]).forEach((v,i)=>{if(v)s.add(100+i)});
  (cfg.shift_registers||[]).forEach(x=>{if(x.latch_pin)s.add(x.latch_pin)});
  // Pines de buses: solo reservan si el elemento está habilitado.
  const m=cfg.modbus||{};if(m.enabled){[m.rx,m.tx,m.de_re].forEach(p=>{if(p)s.add(p)})}
  const ca=cfg.can||{};if(ca.enabled){[ca.tx,ca.rx,ca.rs].forEach(p=>{if(p&&p>0)s.add(p)})}
  const l=cfg.lora||{};if(l.enabled){[l.cs,l.rst,l.dio1,l.busy].forEach(p=>{if(p)s.add(p)})}
  const z=cfg.zigbee||{};if(z.enabled){[z.rx,z.tx].forEach(p=>{if(p)s.add(p)})}
  const e=cfg.ethernet||{};if(e.enabled){[e.mdc,e.mdio,e.cs,e.sck,e.miso,e.mosi,e.rst,e.irq].forEach(p=>{if(p&&p>0)s.add(p)})}
  return s;
}
function pinSel(used,cur){
  let h='<option value="0">— sin asignar —</option>';
  for(let p=1;p<=39;p++){
    const taken=(used.has(p)||reservedPins.has(p))&&p!==cur;
    h+='<option value="'+p+'"'+(p===cur?' selected':'')+(taken?' disabled':'')+'>GPIO '+p+(taken?' (ocupado)':'')+'</option>';
  }
  // Pines del MCP23S17 (expansor SPI): disponibles cuando el chip está habilitado (CS != 0).
  if(cfg.mcp23s17_cs){
    for(let i=0;i<16;i++){
      const v=100+i;
      const name='MCP '+((i<8)?'A':'B')+(i%8);
      const taken=used.has(v)&&v!==cur;
      h+='<option value="'+v+'"'+(cur===v?' selected':'')+(taken?' disabled':'')+'>'+name+(taken?' (ocupado)':'')+'</option>';
    }
  }
  return h;
}
function sc18Options(cur){
  let h='<option value="0"'+(cur==0?' selected':'')+'>Nativo (SDA/SCL)</option>';
  (cfg.spi_expanders||[]).forEach(x=>{if(x.type==='SC18IS602B'&&x.cs)h+='<option value="'+x.cs+'"'+(cur==x.cs?' selected':'')+'>SC18IS602B (CS='+x.cs+')</option>'});
  return h;
}
function maxOptions(cur,curPort){
  let h='<option value="0"'+(cur==0?' selected':'')+'>GPIO (RX/TX)</option>';
  (cfg.spi_expanders||[]).forEach(x=>{
    if(x.type==='MAX14830'&&x.cs){
      for(let p=0;p<4;p++){
        h+='<option value="'+x.cs+'" data-p="'+p+'"'+((cur==x.cs&&curPort==p)?' selected':'')+'>MAX14830 CS='+x.cs+' U'+p+'</option>';
      }
    }
  });
  return h;
}
function uartPortOf(id){const s=document.getElementById(id);if(!s)return 0;const o=s.options[s.selectedIndex];return (o&&o.getAttribute('data-p'))?parseInt(o.getAttribute('data-p')):0;}
function mbTcOpts(cur){const o=[['0','NONE'],['1','AUTO'],['2','MAX3485ED'],['3','SN65HVD75DR'],['4','TD501D485H'],['5','ADM2483BRWZ']];let h='';for(const x of o)h+='<option value="'+x[0]+'"'+(cur==x[0]?' selected':'')+'>'+x[1]+'</option>';return h;}
function canTcOpts(cur){const o=[['0','NONE'],['1','AUTO'],['2','SN65HVD233DR'],['3','SN65HVD234DR']];let h='';for(const x of o)h+='<option value="'+x[0]+'"'+(cur==x[0]?' selected':'')+'>'+x[1]+'</option>';return h;}
function render(){
  const list=document.getElementById('sensorList');
  const used=usedPins();
  let h='<div class="catalog">';
  for(const t of TYPES){
    if(t.multi) continue;  // DS18B20 se renderiza en su propia sección
    const key=t.m+(t.ch?'|'+t.ch:'');
    const cur=(cfg.sensors||[]).find(s=>s.model===t.m && (s.channel||'')===(t.ch||''))||{};
    const en=!!cur.enabled;
    const addr=cur.address||0;
    const sda=cur.sda||21,scl=cur.scl||22,pin=cur.pin||0,rx=cur.rx||0,tx=cur.tx||0;
    h+='<div class="cat-item">';
    h+='<label class="switch"><input type="checkbox" data-k="'+key+'" '+(en?'checked':'')+'><span class="sl"></span></label>';
    h+='<label style="flex:1;margin:0 .4rem">'+t.name+' <span class="muted">('+t.i+')</span></label><span class="q" title="'+t.d+'">?</span>';
    if(t.i==='i2c'){
      h+='<span class="muted">ID<select class="a" data-k="'+key+'" style="width:64px"><option value="0"'+(addr==0?' selected':'')+'>auto</option><option value="72"'+(addr==72?' selected':'')+'>0x48</option><option value="73"'+(addr==73?' selected':'')+'>0x49</option><option value="74"'+(addr==74?' selected':'')+'>0x4A</option><option value="75"'+(addr==75?' selected':'')+'>0x4B</option><option value="118"'+(addr==118?' selected':'')+'>0x76</option><option value="119"'+(addr==119?' selected':'')+'>0x77</option><option value="68"'+(addr==68?' selected':'')+'>0x44</option><option value="69"'+(addr==69?' selected':'')+'>0x45</option><option value="35"'+(addr==35?' selected':'')+'>0x23</option><option value="92"'+(addr==92?' selected':'')+'>0x5C</option><option value="56"'+(addr==56?' selected':'')+'>0x38</option><option value="97"'+(addr==97?' selected':'')+'>0x61</option><option value="88"'+(addr==88?' selected':'')+'>0x58</option><option value="90"'+(addr==90?' selected':'')+'>0x5A</option><option value="91"'+(addr==91?' selected':'')+'>0x5B</option></select></span>';
      h+='<span class="muted">Bus<select class="bus" data-k="'+key+'" style="width:118px">'+sc18Options(cur.bus||0)+'</select></span>';
    }else if(t.i==='uart'){
      const urt=cur.uart||0;
      h+='<span class="muted">UART<select class="uart" data-k="'+key+'" onchange="uartChange(this)" style="width:130px">'+maxOptions(urt,cur.uartPort||0)+'</select></span>';
      h+='<span class="muted rxwrap" data-k="'+key+'" '+(urt?'style="display:none"':'')+'>RX<select class="p" data-k="'+key+'" data-p="rx">'+pinSel(used,rx)+'</select> TX<select class="p" data-k="'+key+'" data-p="tx">'+pinSel(used,tx)+'</select></span>';
    }else{
      const src=cur.channel&&cur.channel.startsWith('ads')?'ads':'native';
      h+='<span class="muted">FUENTE<select class="src" data-k="'+key+'" onchange="srcChange(this)" style="width:84px"><option value="native"'+(src==='native'?' selected':'')+'>ADC ESP32</option><option value="ads"'+(src==='ads'?' selected':'')+'>ADS1115</option></select></span>';
      h+='<span class="muted pin-wrap" data-k="'+key+'" '+(src==='ads'?'style="display:none"':'')+'>PIN<select class="p" data-k="'+key+'" data-p="pin">'+pinSel(used,pin)+'</select></span>';
      h+='<span class="muted ch-wrap" data-k="'+key+'" '+(src==='native'?'style="display:none"':'')+'>CANAL<select class="ch" data-k="'+key+'" style="width:70px"><option value="0"'+(pin==0?' selected':'')+'>A0</option><option value="1"'+(pin==1?' selected':'')+'>A1</option><option value="2"'+(pin==2?' selected':'')+'>A2</option><option value="3"'+(pin==3?' selected':'')+'>A3</option></select></span>';
    }
    h+='</div>';
  }
  h+='</div>';
  h+='<div class="muted" style="margin:.6rem 0 .2rem">DS18B20 (bus 1-Wire) — un solo pin para todos, cada uno con su dirección ROM</div>';
  const dspin=(cfg.sensors||[]).find(s=>s.model==='DS18B20')||{};
  h+='<div class="cat-item"><span>PIN del bus 1-Wire</span><select id="dsBusPin">'+pinSel(used,dspin.pin||0)+'</select></div>';
  h+='<div class="catalog" id="dsList">';
  const ds=(cfg.sensors||[]).filter(s=>s.model==='DS18B20');
  ds.forEach((s,i)=>{
    h+='<div class="cat-item"><label class="switch"><input type="checkbox" data-ds="'+i+'" '+(s.enabled!==false?'checked':'')+'><span class="sl"></span></label><span style="flex:1;margin:0 .4rem"><input class="dsid" data-ds="'+i+'" value="'+(s.id||'')+'" placeholder="nombre (ej. interior)" style="width:110px"></span><span class="muted">ROM<input class="dsrom" data-ds="'+i+'" value="'+(s.rom||'')+'" placeholder="16 hex" style="width:140px"></span><button class="sec" onclick="delDs('+i+')">🗑️</button></div>';
  });
  h+='</div>';
  h+='<button class="sec" onclick="addDs()">➕ Añadir DS18B20</button>';
  list.innerHTML=h;
  applyPinLock();
}
function addDs(){cfg.sensors=cfg.sensors||[];cfg.sensors.push({id:'ds18b20_'+(cfg.sensors.filter(s=>s.model==='DS18B20').length+1),model:'DS18B20',enabled:true,pin:0});render();}
function delDs(i){const idx=(cfg.sensors||[]).indexOf((cfg.sensors||[]).filter(s=>s.model==='DS18B20')[i]);if(idx>=0)cfg.sensors.splice(idx,1);render();}
function srcChange(sel){
  const k=sel.getAttribute('data-k');
  const ads=sel.value==='ads';
  const pw=document.querySelector('#sensorList span.pin-wrap[data-k="'+k+'"]');
  const cw=document.querySelector('#sensorList span.ch-wrap[data-k="'+k+'"]');
  if(pw) pw.style.display=ads?'none':'';
  if(cw) cw.style.display=ads?'':'none';
}
function uartChange(sel){
  const k=sel.getAttribute('data-k');
  const rw=document.querySelector('#sensorList span.rxwrap[data-k="'+k+'"]');
  if(rw) rw.style.display=sel.value==='0'?'':'none';
}
function save(){
  const sensors=[];
  document.querySelectorAll('#sensorList input[type=checkbox][data-k]').forEach(cb=>{
    if(!cb.checked) return;
    const key=cb.getAttribute('data-k');
    const t=TYPES.find(x=>(x.m+(x.ch?'|'+x.ch:''))===key);
    if(!t)return;
    const src=document.querySelector('#sensorList select.src[data-k="'+key+'"]');
    const isAds=src&&src.value==='ads';
    const spec={id:t.name.toLowerCase().replace(/[^a-z0-9]/g,''),model:isAds?'ADS1115':t.m,enabled:true,address:0,sda:21,scl:22,bus:0,uart:0,uart_port:0,pin:0,rx:0,tx:0,channel:t.ch||''};
    document.querySelectorAll('#sensorList select.p[data-k="'+key+'"]').forEach(p=>{
      const k=p.getAttribute('data-p');spec[k]=parseInt(p.value)||0;
    });
    const b=document.querySelector('#sensorList select.bus[data-k="'+key+'"]');
    if(b) spec.bus=parseInt(b.value)||0;
    const u=document.querySelector('#sensorList select.uart[data-k="'+key+'"]');
    if(u){spec.uart=parseInt(u.value)||0;const uo=u.options[u.selectedIndex];spec.uart_port=uo&&uo.getAttribute('data-p')?parseInt(uo.getAttribute('data-p')):0;}
    if(isAds){
      // El sensor analógico usa el ADS1115: el pin pasa a ser el canal A0-A3.
      const ch=document.querySelector('#sensorList select.ch[data-k="'+key+'"]');
      if(ch) spec.pin=parseInt(ch.value)||0;
    }
    const a=document.querySelector('#sensorList select.a[data-k="'+key+'"]');
    if(a) spec.address=parseInt(a.value)||0;
    sensors.push(spec);
  });
  document.querySelectorAll('#dsList input[type=checkbox][data-ds]').forEach(cb=>{
    if(!cb.checked) return;
    const i=parseInt(cb.getAttribute('data-ds'),10);
    const id=document.querySelector('#dsList input.dsid[data-ds="'+i+'"]');
    const rom=document.querySelector('#dsList input.dsrom[data-ds="'+i+'"]');
    const busPin=parseInt(document.getElementById('dsBusPin').value)||0;
    sensors.push({id:id?id.value:('ds'+i),model:'DS18B20',enabled:true,pin:busPin,rom:rom?rom.value.trim():''});
  });
  fetch('/api/v1/config/sensors',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({sensors:sensors})}).then(r=>uiAlert(r.ok?'Guardado':'Error')).catch(()=>uiAlert('Error de red'));
}
async function loadPins(r){
  const y=await(await fetch('/api/v1/system')).json();
  let p='<p>Board: '+y.board+' · Flash: '+y.flash_mb+' MB'+(y.demo?' · <b>DEMO</b>':'')+'</p>';
  p+='<p>Origen de pines: <b>'+(y.pins_from_file?'PCB (fijos)':'Web (configurables)')+'</b></p>';
  const m=r.modbus||{},ca=r.can||{},l=r.lora||{},z=r.zigbee||{},e=r.ethernet||{},sd=r.storage||{},mt=r.modbus_tcp||{},b=r.bacnet||{};
  const used=usedPins();
  p+='<div class="catalog">';
  p+='<div class="cat-item"><span>I²C SDA / SCL</span><span>SDA <select id="busI2cSda">'+pinSel(used,r.i2c_sda||21)+'</select> SCL <select id="busI2cScl">'+pinSel(used,r.i2c_scl||22)+'</select> <button class="sec" onclick="saveI2c()">💾 Guardar I²C</button></span></div>';
  p+='<div class="cat-item"><span>SPI SCK / MISO / MOSI</span><span class="muted">'+y.spi_sck+' / '+y.spi_miso+' / '+y.spi_mosi+' (bus compartido)</span></div>';
  p+='<div class="cat-item"><label class="switch"><input type="checkbox" id="busModEn"'+(m.enabled?' checked':'')+'><span class="sl"></span></label><span>Modbus</span><span>UART <select id="busModUart" style="width:128px">'+maxOptions(m.uart||0,m.uart_port||0)+'</select> RX <select id="busModRx">'+pinSel(used,m.rx||16)+'</select> TX <select id="busModTx">'+pinSel(used,m.tx||17)+'</select> TC <select id="busModTc">'+mbTcOpts(m.transceiver!=null?m.transceiver:1)+'</select></span></div>';
  p+='<div class="cat-item"><label class="switch"><input type="checkbox" id="busCanEn"'+(ca.enabled?' checked':'')+'><span class="sl"></span></label><span>CAN TX / RX</span><span>TX <select id="busCanTx">'+pinSel(used,ca.tx||5)+'</select> RX <select id="busCanRx">'+pinSel(used,ca.rx||4)+'</select> TC <select id="busCanTc">'+canTcOpts(ca.transceiver!=null?ca.transceiver:1)+'</select> RS <select id="busCanRs">'+pinSel(used,ca.rs||0)+'</select></span></div>';
  p+='<div class="cat-item"><label class="switch"><input type="checkbox" id="busMtcEn"'+(mt.enabled?' checked':'')+'><span class="sl"></span></label><span>Modbus TCP (servidor)</span><span>Puerto <input id="busMtcPort" value="'+(mt.port||502)+'" style="width:70px"></span></div>';
  p+='<div class="cat-item"><label class="switch"><input type="checkbox" id="busBacEn"'+(b.enabled?' checked':'')+'><span class="sl"></span></label><span>BACnet/IP (servidor)</span><span>Instancia <input id="busBacDev" value="'+(b.device_instance||1000)+'" style="width:70px"> Puerto <input id="busBacPort" value="'+(b.udp_port||47808)+'" style="width:70px"></span></div>';
  p+='<div class="cat-item"><label class="switch"><input type="checkbox" id="busLoraEn"'+(l.enabled?' checked':'')+'><span class="sl"></span></label><span>LoRa CS / RST / DIO1 / BUSY</span><span>CS <select id="busLoraCs">'+pinSel(used,l.cs||10)+'</select> RST <select id="busLoraRst">'+pinSel(used,l.rst||32)+'</select> DIO1 <select id="busLoraDio1">'+pinSel(used,l.dio1||26)+'</select> BUSY <select id="busLoraBusy">'+pinSel(used,l.busy||27)+'</select></span></div>';
  p+='<div class="cat-item"><label class="switch"><input type="checkbox" id="busZigEn"'+(z.enabled?' checked':'')+'><span class="sl"></span></label><span>Zigbee</span><span>UART <select id="busZigUart" style="width:128px">'+maxOptions(z.uart||0,z.uart_port||0)+'</select> RX <select id="busZigRx">'+pinSel(used,z.rx||18)+'</select> TX <select id="busZigTx">'+pinSel(used,z.tx||19)+'</select></span></div>';
  p+='<div class="cat-item"><span>microSD CS (SPI)</span><span>CS <select id="busSdCs">'+pinSel(used,sd.sd_cs||4)+'</select></span></div>';
  if(r.mcp23s17_cs)p+='<div class="cat-item"><span>MCP23S17 (GPIO SPI)</span><span class="muted">CS='+r.mcp23s17_cs+'</span></div>';
  (r.spi_expanders||[]).forEach(x=>{
    if(x.cs)p+='<div class="cat-item"><span>'+(x.type==='SC18IS602B'?'SC18IS602B (I²C)':'MAX14830 (UART)')+'</span><span class="muted">CS='+x.cs+'</span></div>';
  });
  if(y.native_eth){
    p+='<div class="cat-item"><label class="switch"><input type="checkbox" id="busEthEn"'+(e.enabled?' checked':'')+'><span class="sl"></span></label><span>Ethernet RMII</span><span class="muted">MDC=23 MDIO=18 + TXD0..REF_CLK (fijos)</span></div>';
  }else{
    p+='<div class="cat-item"><label class="switch"><input type="checkbox" id="busEthEn"'+(e.enabled?' checked':'')+'><span class="sl"></span></label><span>Ethernet W5500 (SPI)</span><span>CS <select id="busEthCs">'+pinSel(used,e.cs||5)+'</select></span></div>';
  }
  p+='</div>';
  document.getElementById('pinInfo').innerHTML=p;
  applyPinLock();
}
async function saveBuses(){
  const g=id=>document.getElementById(id);
  const eth={enabled:g('busEthEn').checked,mdc:23,mdio:18};
  const ecs=g('busEthCs');if(ecs)eth.cs=parseInt(ecs.value)||5;
  const b={
    sd_cs:parseInt(g('busSdCs').value)||4,
    modbus:{enabled:g('busModEn').checked,rx:parseInt(g('busModRx').value)||16,tx:parseInt(g('busModTx').value)||17,de_re:0,uart:parseInt(g('busModUart').value)||0,uart_port:uartPortOf('busModUart'),transceiver:parseInt(g('busModTc').value)||0},
    can:{enabled:g('busCanEn').checked,tx:parseInt(g('busCanTx').value)||5,rx:parseInt(g('busCanRx').value)||4,transceiver:parseInt(g('busCanTc').value)||0,rs:parseInt(g('busCanRs').value)||0},
    modbus_tcp:{enabled:g('busMtcEn').checked,port:parseInt(g('busMtcPort').value)||502,unit_id:1},
    bacnet:{enabled:g('busBacEn').checked,device_instance:parseInt(g('busBacDev').value)||1000,network_number:0,udp_port:parseInt(g('busBacPort').value)||47808},
    lora:{enabled:g('busLoraEn').checked,cs:parseInt(g('busLoraCs').value)||10,rst:parseInt(g('busLoraRst').value)||14,dio1:parseInt(g('busLoraDio1').value)||26,busy:parseInt(g('busLoraBusy').value)||27},
    zigbee:{enabled:g('busZigEn').checked,rx:parseInt(g('busZigRx').value)||18,tx:parseInt(g('busZigTx').value)||19,uart:parseInt(g('busZigUart').value)||0,uart_port:uartPortOf('busZigUart')},
    ethernet:eth
  };
  try{const r=await fetch('/api/v1/config/buses',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});uiAlert(r.ok?'Guardado. Reiniciando…':'Error')}catch(e){uiAlert('Error de red')}
}
async function saveI2c(){
  const g=id=>document.getElementById(id);
  const b={i2c_sda:parseInt(g('busI2cSda').value)||21,i2c_scl:parseInt(g('busI2cScl').value)||22};
  try{
    const r=await fetch('/api/v1/config/buses',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});
    uiAlert(r.ok?'Guardado. Reiniciando…':'Error');
  }catch(e){uiAlert('Error de red')}
}
function renderIo(){
  const list=document.getElementById('ioList');
  const mCs=cfg.mcp23s17_cs||0;
  const mPins=cfg.mcp23s17_pins||[];
  const used=usedPins();
  let h='';
  if(mcpEnabled){
  // MCP23S17 (expansor GPIO SPI)
  h+='<div class="muted" style="margin:.5rem 0 .2rem;font-weight:600">MCP23S17 — expansor GPIO SPI (16 pines) <span class="q" title="Expansor GPIO por SPI de 16 pines (2 puertos A/B). Tensión 1.8-5.5V (lógica del bus 3.3V del ESP32).">?</span></div>';
  h+='<div class="catalog">';
  h+='<div class="cat-item"><span>Chip Select (CS)</span><select id="mcpCs">'+pinSel(used,mCs)+'</select></div>';
  h+='<div class="cat-item"><span>Pines A0-A7</span><span class="muted">';
  for(let i=0;i<8;i++){ h+=sel('mp'+i, mPins[i]!==undefined?mPins[i]:0, 'A'+i); }
  h+='</span></div>';
  h+='<div class="cat-item"><span>Pines B0-B7</span><span class="muted">';
  for(let i=0;i<8;i++){ h+=sel('mp'+(i+8), mPins[i+8]!==undefined?mPins[i+8]:0, 'B'+i); }
  h+='</span></div>';
  h+='</div>';
  }
  // Expansores SPI (UART/I²C): MAX14830 / SC18IS602B. Solo configuran CS.
  h+='<div class="muted" style="margin:.5rem 0 .2rem;font-weight:600">Expansores SPI (UART / I²C) <span class="q" title="MAX14830 = 4 puertos UART por SPI; SC18IS602B = bus I²C por SPI. Solo se configura el chip-select (CS).">?</span></div>';
  h+='<div class="catalog" id="spxList">';
  (cfg.spi_expanders||[]).forEach((x,i)=>{
    const label=x.type==='SC18IS602B'?'SC18IS602B (I²C)':'MAX14830 (UART)';
    h+='<div class="cat-item"><span>'+label+'</span><span>CS <select class="spxcs" data-spx="'+i+'">'+pinSel(used,x.cs||0)+'</select></span><button class="sec" onclick="delSpx('+i+')">🗑️</button></div>';
  });
  h+='</div>';
  h+='<button class="sec" onclick="addSpx()">➕ Añadir expansor SPI</button>';
  // Registros de desplazamiento (cascada) — solo si está habilitado por flag.
  if(shiftEnabled){
    h+='<div class="muted" style="margin:.5rem 0 .2rem;font-weight:600">Registros de desplazamiento (cascada) <span class="q" title="74HC595 = 8 salidas; 74HC165 = 8 entradas. Alimentación típica 5V, pero las señales al ESP32 deben ser de 3.3V. DAT/CLK usan MOSI/SCLK del bus SPI; cada chip tiene su propio LATCH.">?</span></div>';
    h+='<div class="catalog" id="shList">';
    (cfg.shift_registers||[]).forEach((s,i)=>{
      const isOut=s.type!=='74HC165';
      h+='<div class="cat-item"><span>Tipo<select class="sht" data-sh="'+i+'" style="width:120px"><option value="74HC595"'+(isOut?' selected':'')+'>74HC595 (salida)</option><option value="74HC165"'+(s.type==='74HC165'?' selected':'')+'>74HC165 (entrada)</option></select></span><span class="muted">LATCH<input class="shl" data-sh="'+i+'" value="'+(s.latch_pin||0)+'" style="width:44px"></span><span class="muted">Pines ';
      for(let p=0;p<8;p++){ h+='<label style="font-size:.62rem;margin-right:.2rem">'+(isOut?'Q':'D')+p+'<input type="checkbox" class="shp" data-sh="'+i+'" data-p="'+p+'" '+((s.pins&&s.pins[p])?'checked':'')+'></label>'; }
      h+='</span><button class="sec" onclick="delSh('+i+')">🗑️</button></div>';
    });
    h+='</div>';
    h+='<button class="sec" onclick="addSh()">➕ Añadir registro</button>';
  }
  if(pcaEnabled){
    h+='<div class="muted" style="margin:.5rem 0 .2rem;font-weight:600">PCA9685 — expansor PWM I²C (16 canales) <span class="q" title="16 canales PWM para válvulas/dimmers/servos. Duty de 12 bits (0-4095).">?</span></div>';
    h+='<div class="catalog">';
    const pcaAddr=cfg.pca9685_addr||0, pcaFreq=cfg.pca9685_freq||50, pcaCh=cfg.pca9685_channels||[];
    h+='<div class="cat-item"><span>Dirección I²C</span>'+hexSel('pcaAddr',pcaAddr,0x40,16)+'<span class="muted">Frecuencia (Hz)</span><input id="pcaFreq" value="'+pcaFreq+'" style="width:56px"></div>';
    h+='<div class="cat-item"><span>Canales 0-7 (duty 0-4095)</span><span class="muted">';
    for(let i=0;i<8;i++){ h+='<label style="font-size:.62rem;margin-right:.2rem">'+i+'<input id="pc'+i+'" value="'+(pcaCh[i]||0)+'" style="width:48px"></label>'; }
    h+='</span></div>';
    h+='<div class="cat-item"><span>Canales 8-15</span><span class="muted">';
    for(let i=0;i<8;i++){ h+='<label style="font-size:.62rem;margin-right:.2rem">'+(i+8)+'<input id="pc'+(i+8)+'" value="'+(pcaCh[i+8]||0)+'" style="width:48px"></label>'; }
    h+='</span></div>';
    h+='</div>';
  }
  if(pcfEnabled){
    h+='<div class="muted" style="margin:.5rem 0 .2rem;font-weight:600">PCF8574/8575 — expansor GPIO I²C <span class="q" title="PCF8574 = 8 pines; PCF8575 = 16 pines. Cuasi-bidireccional: para leer un pin debe quedar en alto.">?</span></div>';
    h+='<div class="catalog">';
    const pcfAddr=cfg.pcf8574_addr||0, pcfType=cfg.pcf8574_type||'PCF8574', pcfPins=cfg.pcf8574_pins||[];
    const pcfN=(pcfType==='PCF8575')?16:8;
    h+='<div class="cat-item"><span>Dirección I²C</span>'+hexSel('pcfAddr',pcfAddr,0x20,8)+'<span class="muted">Tipo</span><select id="pcfType" onchange="renderIo()"><option value="PCF8574"'+(pcfType==='PCF8574'?' selected':'')+'>PCF8574 (8)</option><option value="PCF8575"'+(pcfType==='PCF8575'?' selected':'')+'>PCF8575 (16)</option></select></div>';
    h+='<div class="cat-item"><span>Pines P0-P'+(pcfN-1)+'</span><span class="muted">';
    for(let i=0;i<pcfN;i++){ h+=sel('pf'+i, pcfPins[i]!==undefined?pcfPins[i]:0, 'P'+i); }
    h+='</span></div>';
    h+='</div>';
  }
  if(sc16Enabled){
    h+='<div class="muted" style="margin:.5rem 0 .2rem;font-weight:600">SC16IS752 — UART dual I²C <span class="q" title="2 puertos UART (A/B) por bus I²C. Comparten el mismo baudrate.">?</span></div>';
    h+='<div class="catalog">';
    const sc16Addr=cfg.sc16is752_addr||0, sc16Baud=cfg.sc16is752_baud||9600;
    h+='<div class="cat-item"><span>Dirección I²C</span>'+hexSel('sc16Addr',sc16Addr,0x48,16)+'<span class="muted">Baudios</span><input id="sc16Baud" value="'+sc16Baud+'" style="width:72px"></div>';
    h+='</div>';
  }
  if(sc18Enabled){
    h+='<div class="muted" style="margin:.5rem 0 .2rem;font-weight:600">SC18IS602B — puente I²C→SPI <span class="q" title="Expone un bus SPI maestro por I²C. El reloj SPI se mapea a una velocidad fija (58-1843 kHz).">?</span></div>';
    h+='<div class="catalog">';
    const sc18Addr=cfg.sc18is602b_addr||0, sc18Clk=cfg.sc18is602b_spi_clock||100000, sc18Mode=cfg.sc18is602b_spi_mode||0;
    let sc18Modes='';for(let i=0;i<4;i++){sc18Modes+='<option value="'+i+'"'+(sc18Mode==i?' selected':'')+'>'+i+'</option>';}
    h+='<div class="cat-item"><span>Dirección I²C</span>'+hexSel('sc18Addr',sc18Addr,0x28,8)+'<span class="muted">Reloj (Hz)</span><input id="sc18Clk" value="'+sc18Clk+'" style="width:72px"><span class="muted">Modo</span><select id="sc18Mode">'+sc18Modes+'</select></div>';
    h+='</div>';
  }
  if(tcaEnabled){
    h+='<div class="muted" style="margin:.5rem 0 .2rem;font-weight:600">TCA9548A — mux I²C (8 canales) <span class="q" title="Multiplexa el bus I²C en 8 canales. Permite varios dispositivos con la misma dirección.">?</span></div>';
    h+='<div class="catalog">';
    const tcaAddr=cfg.tca9548a_addr||0, tcaCh=cfg.tca9548a_channel||0;
    let tcaOpts='';for(let i=0;i<8;i++){tcaOpts+='<option value="'+i+'"'+(tcaCh==i?' selected':'')+'>'+i+'</option>';}
    h+='<div class="cat-item"><span>Dirección I²C</span>'+hexSel('tcaAddr',tcaAddr,0x70,8)+'<span class="muted">Canal</span><select id="tcaCh">'+tcaOpts+'</select></div>';
    h+='</div>';
  }
  if(adsEnabled){
    h+='<div class="muted" style="margin:.5rem 0 .2rem;font-weight:600">ADS1115 — ADC 16-bit (4 canales) <span class="q" title="ADC de precisión por I²C (A0-A3). Marca los canales a leer.">?</span></div>';
    h+='<div class="catalog">';
    const adsAddr=cfg.ads1115_addr||0, adsCh=cfg.ads1115_channels||[];
    h+='<div class="cat-item"><span>Dirección I²C</span>'+hexSel('adsAddr',adsAddr,0x48,4)+'<span class="muted">Canales A0-A3</span>';
    for(let i=0;i<4;i++){h+='<label style="font-size:.62rem;margin-right:.2rem">A'+i+'<input type="checkbox" id="ad'+i+'" '+((adsCh[i])?'checked':'')+'></label>';}
    h+='</div>';
    h+='</div>';
  }
  list.innerHTML=h;
  applyPinLock();
}
function sel(id,val,label){return '<span style="margin-right:.3rem">'+label+'<select id="'+id+'" style="width:80px"><option value="0"'+(val==0?' selected':'')+'>—</option><option value="1"'+(val==1?' selected':'')+'>out</option><option value="2"'+(val==2?' selected':'')+'>in</option></select></span>';}
function hexSel(id,cur,base,count){let h='<select id="'+id+'"><option value="0"'+(cur==0?' selected':'')+'>— deshabilitado —</option>';for(let i=0;i<count;i++){const a=base+i;h+='<option value="'+a+'"'+(cur==a?' selected':'')+'>0x'+a.toString(16).toUpperCase().padStart(2,'0')+'</option>';}h+='</select>';return h;}
function addSh(){
  uiModal('¿Qué chip agregar?','',[
    {t:'74HC595 (8 salidas)',ok:()=>{cfg.shift_registers=cfg.shift_registers||[];cfg.shift_registers.push({type:'74HC595',latch_pin:0,pins:[0,0,0,0,0,0,0,0]});renderIo()}},
    {t:'74HC165 (8 entradas)',ok:()=>{cfg.shift_registers=cfg.shift_registers||[];cfg.shift_registers.push({type:'74HC165',latch_pin:0,pins:[0,0,0,0,0,0,0,0]});renderIo()},sec:true}
  ]);
}
function delSh(i){cfg.shift_registers.splice(i,1);renderIo();}
function addSpx(){
  uiModal('¿Qué expansor SPI?','',[
    {t:'MAX14830 (UART por SPI)',ok:()=>{cfg.spi_expanders=cfg.spi_expanders||[];cfg.spi_expanders.push({type:'MAX14830',cs:0});renderIo()}},
    {t:'SC18IS602B (I²C por SPI)',ok:()=>{cfg.spi_expanders=cfg.spi_expanders||[];cfg.spi_expanders.push({type:'SC18IS602B',cs:0});renderIo()},sec:true}
  ]);
}
function delSpx(i){cfg.spi_expanders.splice(i,1);renderIo();}
function saveIo(){
  const body={gpio:[]};
  if(mcpEnabled){
    const pins=[];
    for(let i=0;i<16;i++){ pins.push(parseInt(document.getElementById('mp'+i).value)||0); }
    body.mcp23s17_cs=parseInt(document.getElementById('mcpCs').value)||0;
    body.mcp23s17_pins=pins;
  }
  const shift=[];
  if(shiftEnabled){
    document.querySelectorAll('#shList .cat-item').forEach((row,i)=>{
      const t=row.querySelector('select.sht'), l=row.querySelector('input.shl');
      const sp=[];
      row.querySelectorAll('input.shp').forEach(cb=>sp.push(cb.checked?1:0));
      shift.push({type:t.value,latch:parseInt(l.value)||0,pins:sp});
    });
    body.shift_registers=shift;
  }
  const spx=[];
  document.querySelectorAll('#spxList select.spxcs').forEach((sel,i)=>{
    const t=(cfg.spi_expanders&&cfg.spi_expanders[i])?cfg.spi_expanders[i].type:'MAX14830';
    spx.push({type:t,cs:parseInt(sel.value)||0});
  });
  body.spi_expanders=spx;
  if(pcaEnabled){
    const ch=[];
    for(let i=0;i<16;i++){ ch.push(parseInt(document.getElementById('pc'+i).value)||0); }
    body.pca9685_addr=parseInt(document.getElementById('pcaAddr').value)||0;
    body.pca9685_freq=parseInt(document.getElementById('pcaFreq').value)||50;
    body.pca9685_channels=ch;
  }
  if(pcfEnabled){
    const n=(document.getElementById('pcfType').value==='PCF8575')?16:8;
    const pins=[];
    for(let i=0;i<n;i++){ pins.push(parseInt(document.getElementById('pf'+i).value)||0); }
    while(pins.length<16){ pins.push(0); }
    body.pcf8574_addr=parseInt(document.getElementById('pcfAddr').value)||0;
    body.pcf8574_type=document.getElementById('pcfType').value;
    body.pcf8574_pins=pins;
  }
  if(sc16Enabled){
    body.sc16is752_addr=parseInt(document.getElementById('sc16Addr').value)||0;
    body.sc16is752_baud=parseInt(document.getElementById('sc16Baud').value)||9600;
  }
  if(sc18Enabled){
    body.sc18is602b_addr=parseInt(document.getElementById('sc18Addr').value)||0;
    body.sc18is602b_spi_clock=parseInt(document.getElementById('sc18Clk').value)||100000;
    body.sc18is602b_spi_mode=parseInt(document.getElementById('sc18Mode').value)||0;
  }
  if(tcaEnabled){
    body.tca9548a_addr=parseInt(document.getElementById('tcaAddr').value)||0;
    body.tca9548a_channel=parseInt(document.getElementById('tcaCh').value)||0;
  }
  if(adsEnabled){
    const ch=[];
    for(let i=0;i<4;i++){ ch.push(document.getElementById('ad'+i).checked?1:0); }
    body.ads1115_addr=parseInt(document.getElementById('adsAddr').value)||0;
    body.ads1115_channels=ch;
  }
  fetch('/api/v1/config/io',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)}).then(r=>uiAlert(r.ok?'Guardado':'Error')).catch(()=>uiAlert('Error de red'));
}
function applyPinLock(){
  const note=document.getElementById('pinLockNote');
  if(note){if(pinsLocked){const L=(document.documentElement.lang==='en')?'en':'es';note.textContent=pinsFromFile?I18N[L].pins_fixed_pcb:I18N[L].pins_locked_ap;note.style.display=''}else{note.style.display='none'}}
  if(!pinsLocked)return;
  document.querySelectorAll('#sensorList select.p,#sensorList select.bus,#sensorList select.uart,#sensorList select.src,#dsBusPin').forEach(el=>el.disabled=true);
  document.querySelectorAll('#pinInfo select').forEach(el=>el.disabled=true);
  document.querySelectorAll('#ioList select,#ioList input.shl,#ioList input.shp').forEach(el=>el.disabled=true);
}
load();
</script>
)html";
  body.replace("__SENSOR_CATALOG__",
                  coreHooks().sensorCatalogJson
                      ? coreHooks().sensorCatalogJson()
                      : String("[]"));
  serveAuthedPage(server_, authed, body);
}

bool HttpServer::webAuthed() {
  const SecurityConfig& sec = core_->config().get().security;
  if (sec.password.length() == 0) {
    return true;  // sin login configurado → abierto (primera configuración)
  }
  return sessionAuthorized() || authorized();
}

bool HttpServer::pinsLocked() const {
  // Los pines solo se editan en la variante PCB (SEMA_PINS_FROM_FILE=1) o cuando
  // WiFi está habilitado y en modo STA (operando). En modo AP o si WiFi está
  // completamente deshabilitado, los pines son editables.
  if (SEMA_PINS_FROM_FILE != 0) {
    return true;  // variante PCB: pines fijos
  }
  // Si WiFi no está inicializado (deshabilitado por flag SEMA_USE_WEB=0), permitir edición
  if (!core_->wifi().isInitialized()) {
    return false;
  }
  // Solo bloquear en modo STA (operando), no en AP
  return !core_->wifi().isAp();
}

bool HttpServer::sessionAuthorized() {
  if (sessionStartMs_ == 0 || millis() - sessionStartMs_ > kSessionTimeoutMs) {
    return false;
  }
  if (!server_.hasHeader("Cookie")) {
    return false;
  }
  const String cookie = server_.header("Cookie");
  if (cookie.indexOf("sema_auth=" + sessionToken_) < 0) {
    return false;
  }
  sessionStartMs_ = millis();  // sesión deslizante: refresca al validar
  return true;
}

void HttpServer::onLoginPage() {
  server_.send(200, "text/html", kLoginHtml);
}

void HttpServer::onLoginPost() {
  const uint32_t now = millis();
  // Rate limiting (D-0048): bloquea tras 5 intentos fallidos durante 60 s.
  if (now < lockoutUntilMs_) {
    server_.send(429, "text/plain", "Demasiados intentos. Reintentá más tarde.");
    return;
  }

  const String user = server_.arg("username");
  const String password = server_.arg("password");
  const SecurityConfig& sec = core_->config().get().security;
  const String uname = sec.username.length() ? sec.username : "admin";
  const bool ok = (sec.password.length() > 0 && user == uname && password == sec.password);
  if (ok) {
    failedLogins_ = 0;
    lockoutUntilMs_ = 0;
    sessionStartMs_ = millis();
    server_.sendHeader("Set-Cookie", "sema_auth=" + sessionToken_ + "; Path=/; HttpOnly; SameSite=Strict");
    server_.sendHeader("Location", "/");
    server_.send(302, "text/plain", "");
  } else {
    ++failedLogins_;
    if (failedLogins_ >= 5) {
      failedLogins_ = 0;
      lockoutUntilMs_ = now + 60000;
    }
    server_.send(401, "text/html", kLoginHtml);
  }
}

void HttpServer::onLogout() {
  sessionStartMs_ = 0;
  server_.sendHeader("Set-Cookie", "sema_auth=; Path=/; Max-Age=0; SameSite=Strict");
  server_.sendHeader("Location", "/");
  server_.send(302, "text/plain", "");
}

void HttpServer::onStatus() {
  DynamicJsonDocument doc(256);
  doc["station"] = core_->config().get().station.id;
  doc["name"] = core_->config().get().station.name;
  doc["firmware"] = SEMA_FW_VERSION;
  doc["uptime_s"] = millis() / 1000;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onHealth() {
  DynamicJsonDocument doc(768);
  const HealthMonitor& h = core_->health();
  doc["status"] = h.status();
  doc["uptime_s"] = h.uptimeSeconds();
  doc["free_heap"] = ESP.getFreeHeap();
  doc["sensors"]["total"] = core_->sensors().count();
  doc["sensors"]["online"] = core_->sensors().onlineCount();
  doc["sensors"]["error"] = core_->sensors().count() - core_->sensors().onlineCount();
  JsonArray tasks = doc.createNestedArray("tasks");
  for (size_t i = 0; i < h.taskCount(); ++i) {
    JsonObject o = tasks.createNestedObject();
    o["name"] = h.taskName(i);
    o["healthy"] = h.taskHealthy(h.taskName(i));
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onHealthReset() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  // Resetear contadores de salud del HealthMonitor
  core_->health().reset();
  DynamicJsonDocument doc(256);
  doc["ok"] = true;
  doc["message"] = "Health counters reset";
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onHealthReeval() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  // Forzar re-evaluación inmediata de salud
  core_->health().tick();
  core_->health().taskHeartbeat("core.heartbeat");
  core_->health().taskHeartbeat("sensors.read");
  // Actualizar stats de sensores
  core_->health().setSensorStats(core_->sensors().onlineCount(), core_->sensors().count());
  
  DynamicJsonDocument doc(256);
  doc["ok"] = true;
  doc["message"] = "Health re-evaluated";
  doc["status"] = core_->health().status();
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onMdns() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  const bool mdnsStarted = core_->wifi().mdnsStarted();
  const String mdnsHostname = core_->wifi().mdnsHostname();
  const String localIP = core_->wifi().localIP();
  
  DynamicJsonDocument doc(512);
  doc["mdns_started"] = mdnsStarted;
  doc["mdns_hostname"] = mdnsHostname;
  doc["mdns_url"] = mdnsStarted ? ("http://" + mdnsHostname + ".local/") : "";
  doc["local_ip"] = localIP;
  doc["sta_mode"] = !core_->wifi().isAp();
  
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onBackup() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  // Respaldo autodescriptivo: configuración completa + metadatos (D-0044/D-0046).
  // Los campos "backup_*"/"firmware"/"timestamp" se ignoran al restaurar.
  String cfg;
  if (!core_->config().toJson(cfg)) {
    server_.send(500, "application/json", "{\"error\":\"serialization failed\"}");
    return;
  }
  DynamicJsonDocument doc(8192);
  if (deserializeJson(doc, cfg)) {
    server_.send(500, "application/json", "{\"error\":\"internal\"}");
    return;
  }
  doc["backup_format"] = "sema-backup";
  doc["backup_version"] = 1;
  doc["firmware"] = SEMA_FW_VERSION;
  doc["timestamp"] = millis() / 1000;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onSystem() {
  DynamicJsonDocument doc(2048);
  doc["id"] = core_->config().get().station.id;
  doc["name"] = core_->config().get().station.name;
  doc["firmware"] = SEMA_FW_VERSION;
  doc["hw"] = SEMA_HW_VERSION;
  doc["config_schema"] = SEMA_CONFIG_SCHEMA_VERSION;
  doc["protocol"] = SEMA_PROTOCOL_VERSION;
  doc["board"] = SEMA_BOARD_ID;
  doc["flash_mb"] = SEMA_FLASH_MB;
  doc["pins_from_file"] = (SEMA_PINS_FROM_FILE != 0);
  doc["ap_mode"] = core_->wifi().isAp();
  doc["demo"] = (SEMA_DEMO != 0);
  doc["native_eth"] = (SEMA_NATIVE_ETH != 0);
  doc["spi_sck"] = SEMA_SPI_SCK;
  doc["spi_miso"] = SEMA_SPI_MISO;
  doc["spi_mosi"] = SEMA_SPI_MOSI;
  doc["sd_cs"] = SEMA_PIN_SD_CS;
  doc["sd_enabled"] = core_->config().get().storage.sdEnabled;
  doc["history_available"] = core_->history().sdEnabled();
  doc["shift_enabled"] = (SEMA_USE_SHIFT != 0);
  doc["mcp23s17_enabled"] = (SEMA_USE_MCP23S17 != 0);
  doc["pca9685_enabled"] = (SEMA_USE_PCA9685 != 0);
  doc["pcf8574_enabled"] = (SEMA_USE_PCF8574 != 0);
  doc["sc16is752_enabled"] = (SEMA_USE_SC16IS752 != 0);
  doc["sc18is602b_enabled"] = (SEMA_USE_SC18IS602B != 0);
  doc["tca9548a_enabled"] = (SEMA_USE_TCA9548A != 0);
  doc["ads1115_enabled"] = (SEMA_USE_ADS1115 != 0);
  doc["modbus_tcp_enabled"] = (SEMA_USE_MODBUS_TCP != 0);
  doc["bacnet_enabled"] = (SEMA_USE_BACNET != 0);
  doc["mesh_enabled"] = (SEMA_USE_MESH_ESPNOW != 0);
  doc["esp_temp"] = temperatureRead() - 10.0f;  // corrección aproximada del sensor interno
  doc["restart_count"] = core_->restartCount();
  doc["reset_reason"] = esp_reset_reason();
  doc["wifi_ssid"] = core_->config().get().network.ssid;
  doc["wifi_ip"] = core_->wifi().localIP();
  doc["wifi_host"] = core_->config().get().network.hostname;
  doc["wifi_mdns"] = core_->wifi().mdnsStarted();
  // Pines reservados por el hardware (no disponibles para sensores/salidas).
  JsonArray reserved = doc.createNestedArray("reserved_pins");
  // Bus SPI (SCK/MISO/MOSI) — dedicados al bus, no disponibles como GPIO.
  reserved.add(SEMA_SPI_SCK);
  reserved.add(SEMA_SPI_MISO);
  reserved.add(SEMA_SPI_MOSI);
#if SEMA_NATIVE_ETH && SEMA_USE_ETHERNET
  // Ethernet RMII — reservados solo si Ethernet nativo está habilitado.
  if (core_->config().get().ethernet.enabled) {
    const uint8_t rp[] = {SEMA_PIN_ETH_MDC, SEMA_PIN_ETH_MDIO, SEMA_PIN_ETH_TXD0,
                          SEMA_PIN_ETH_TXD1, SEMA_PIN_ETH_TX_EN, SEMA_PIN_ETH_RXD0,
                          SEMA_PIN_ETH_RXD1, SEMA_PIN_ETH_CRS_DV, SEMA_PIN_ETH_RX_ER,
                          SEMA_PIN_ETH_REF_CLK};
    for (uint8_t p : rp) reserved.add(p);
  }
#endif
  doc["firmware_file"] =
      String("sema_") + SEMA_FW_VERSION + "_" + SEMA_BOARD_ID + ".bin";
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onConfig() {
  // La config expone claves (api_key/server_key): requiere autenticación.
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  String out;
  if (core_->config().toJson(out)) {
    server_.send(200, "application/json", out);
  } else {
    server_.send(500, "application/json", "{\"error\":\"serialization failed\"}");
  }
}

// Verifica si una clave API tiene el rol requerido
static bool checkRole(const String& rolesJson, const String& key, base::ApiRole requiredRole) {
  if (rolesJson.length() == 0) return false;
  DynamicJsonDocument doc(1024);
  if (deserializeJson(doc, rolesJson)) return false;
  const char* roleStr = doc[key] | "";
  if (roleStr[0] == '\0') return false;
  
  base::ApiRole keyRole = base::ApiRole::None;
  if (strcmp(roleStr, "viewer") == 0) keyRole = base::ApiRole::Viewer;
  else if (strcmp(roleStr, "operator") == 0) keyRole = base::ApiRole::Operator;
  else if (strcmp(roleStr, "admin") == 0) keyRole = base::ApiRole::Admin;
  else if (strcmp(roleStr, "central_server") == 0) keyRole = base::ApiRole::CentralServer;
  
  return static_cast<uint8_t>(keyRole) >= static_cast<uint8_t>(requiredRole);
}

bool HttpServer::authorized() {
  // Credenciales: web local (api_key), Servidor Central (server_key) y las
  // claves adicionales con nombre (extra_keys). Sin claves → permitir.
  const SecurityConfig& sec = core_->config().get().security;
  if (sec.apiKey.length() == 0 && sec.serverKey.length() == 0 &&
      sec.extraKeys.length() == 0) {
    return true;  // sin claves configuradas → permitir (primera configuración)
  }
  if (!server_.hasHeader("X-API-Key")) {
    return false;
  }
  const String key = server_.header("X-API-Key");
  if (sec.apiKey.length() > 0 && key == sec.apiKey) {
    return true;  // apiKey siempre tiene rol admin
  }
  if (sec.serverKey.length() > 0 && key == sec.serverKey) {
    return checkRole(sec.roles, key, base::ApiRole::CentralServer);
  }
  if (sec.extraKeys.length() > 0) {
    DynamicJsonDocument doc(1024);
    if (!deserializeJson(doc, sec.extraKeys)) {
      for (JsonPair p : doc.as<JsonObject>()) {
        if (String(p.value().as<const char*>()) == key) {
          // Verificar rol para claves extra
          return checkRole(sec.roles, p.key().c_str(), base::ApiRole::Operator);
        }
      }
    }
  }
  return false;
}

// Verifica autorización con rol específico
bool HttpServer::authorized(base::ApiRole requiredRole) {
  const SecurityConfig& sec = core_->config().get().security;
  if (sec.apiKey.length() == 0 && sec.serverKey.length() == 0 &&
      sec.extraKeys.length() == 0) {
    return requiredRole == base::ApiRole::None;
  }
  if (!server_.hasHeader("X-API-Key")) {
    return false;
  }
  const String key = server_.header("X-API-Key");
  if (sec.apiKey.length() > 0 && key == sec.apiKey) {
    return requiredRole <= base::ApiRole::Admin;
  }
  if (sec.serverKey.length() > 0 && key == sec.serverKey) {
    return checkRole(sec.roles, key, requiredRole);
  }
  if (sec.extraKeys.length() > 0) {
    DynamicJsonDocument doc(1024);
    if (!deserializeJson(doc, sec.extraKeys)) {
      for (JsonPair p : doc.as<JsonObject>()) {
        if (String(p.value().as<const char*>()) == key) {
          return checkRole(sec.roles, p.key().c_str(), requiredRole);
        }
      }
    }
  }
  return false;
}

void HttpServer::onConfigNetwork() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"body required\"}");
    return;
  }
  DynamicJsonDocument doc(512);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  Config next = core_->config().get();
  if (doc.containsKey("mode")) next.network.mode = doc["mode"] | "STA";
  if (doc.containsKey("ssid")) next.network.ssid = doc["ssid"] | "";
  if (doc.containsKey("password")) next.network.password = doc["password"] | "";
  if (doc.containsKey("hostname")) next.network.hostname = doc["hostname"] | "";
  if (doc.containsKey("mdns")) next.network.mdns = doc["mdns"] | true;
  if (doc.containsKey("ip")) next.network.ip = doc["ip"] | "";
  if (doc.containsKey("gateway")) next.network.gateway = doc["gateway"] | "";
  if (doc.containsKey("subnet")) next.network.subnet = doc["subnet"] | "";
  if (doc.containsKey("dns")) next.network.dns = doc["dns"] | "";
  if (!core_->config().apply(next)) {
    server_.send(500, "application/json", "{\"error\":\"config apply failed\"}");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
  // Auto-reinicio para aplicar el cambio de red (AP → STA o viceversa).
  delay(300);
  ESP.restart();
}

void HttpServer::onConfigSensors() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"body required\"}");
    return;
  }
  DynamicJsonDocument doc(8192);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const Config& cur = core_->config().get();
  Config next = cur;
  next.sensors.clear();
  const bool pinsLocked = this->pinsLocked();
  JsonArray arr = doc["sensors"].as<JsonArray>();
  for (JsonObject o : arr) {
    SensorSpec s;
    s.id = o["id"] | "";
    s.model = o["model"] | "";
    s.enabled = o["enabled"] | false;
    s.address = o["address"] | 0;
    s.rom = o["rom"] | "";
    s.sda = o["sda"] | 21;
    s.scl = o["scl"] | 22;
    s.pin = o["pin"] | 0;
    s.rxPin = o["rx"] | 0;
    s.txPin = o["tx"] | 0;
    s.channel = o["channel"] | "";
    s.unit = o["unit"] | "";
    s.scale = o["scale"] | 1.0f;
    s.offset = o["offset"] | 0.0f;
    if (pinsLocked) {
      // Pines bloqueados: conservá los del sensor ya existente (match por id o model+channel).
      // Los flags `enabled` sí se aplican siempre; un sensor nuevo queda con pines por defecto.
      for (const SensorSpec& old : cur.sensors) {
        const bool same = (s.id.length() > 0 && s.id == old.id) ||
                          (s.id.length() == 0 && s.model == old.model && s.channel == old.channel);
        if (same) {
          s.sda = old.sda;
          s.scl = old.scl;
          s.bus = old.bus;
          s.uart = old.uart;
          s.uartPort = old.uartPort;
          s.pin = old.pin;
          s.rxPin = old.rxPin;
          s.txPin = old.txPin;
          break;
        }
      }
    }
    next.sensors.push_back(s);
  }
  if (!core_->config().apply(next)) {
    server_.send(500, "application/json", "{\"error\":\"config apply failed\"}");
    return;
  }
  core_->applySensors();
  server_.send(200, "application/json", "{\"ok\":true}");
}

void HttpServer::onConfigIo() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"body required\"}");
    return;
  }
  DynamicJsonDocument doc(4096);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  Config next = core_->config().get();
  const bool pinsLocked = this->pinsLocked();
  if (!pinsLocked && doc.containsKey("mcp23s17_cs")) {
    next.mcp23s17.csPin = doc["mcp23s17_cs"] | 0;
    JsonArray mp = doc["mcp23s17_pins"].as<JsonArray>();
    for (int i = 0; i < 16 && i < static_cast<int>(mp.size()); ++i) {
      next.mcp23s17.pinModes[i] = mp[i] | 0;
    }
  }
  // I²C (dirección) y modos de canal no son pines GPIO: se aplican siempre.
  if (doc.containsKey("pca9685_addr")) {
    next.pca9685.address = doc["pca9685_addr"] | 0;
    next.pca9685.frequency = doc["pca9685_freq"] | 50;
    JsonArray pc = doc["pca9685_channels"].as<JsonArray>();
    for (int i = 0; i < 16 && i < static_cast<int>(pc.size()); ++i) {
      next.pca9685.channels[i] = pc[i] | 0;
    }
  }
  if (doc.containsKey("pcf8574_addr")) {
    next.pcf8574.address = doc["pcf8574_addr"] | 0;
    next.pcf8574.type = doc["pcf8574_type"] | "PCF8574";
    JsonArray pf = doc["pcf8574_pins"].as<JsonArray>();
    for (int i = 0; i < 16 && i < static_cast<int>(pf.size()); ++i) {
      next.pcf8574.pinModes[i] = pf[i] | 0;
    }
  }
  if (doc.containsKey("sc16is752_addr")) {
    next.sc16is752.address = doc["sc16is752_addr"] | 0;
    next.sc16is752.baudrate = doc["sc16is752_baud"] | 9600;
  }
  if (doc.containsKey("sc18is602b_addr")) {
    next.sc18is602b.address = doc["sc18is602b_addr"] | 0;
    next.sc18is602b.spiClock = doc["sc18is602b_spi_clock"] | 100000;
    next.sc18is602b.spiMode = doc["sc18is602b_spi_mode"] | 0;
  }
  if (doc.containsKey("tca9548a_addr")) {
    next.tca9548a.address = doc["tca9548a_addr"] | 0;
    next.tca9548a.activeChannel = doc["tca9548a_channel"] | 0;
  }
  if (doc.containsKey("ads1115_addr")) {
    next.ads1115.address = doc["ads1115_addr"] | 0;
    JsonArray ad = doc["ads1115_channels"].as<JsonArray>();
    for (int i = 0; i < 4 && i < static_cast<int>(ad.size()); ++i) {
      next.ads1115.channels[i] = ad[i] | 0;
    }
  }
#if SEMA_USE_SHIFT
  if (!pinsLocked && doc.containsKey("shift_registers")) {
    next.shiftRegisters.clear();
    JsonArray sr = doc["shift_registers"].as<JsonArray>();
    for (JsonObject o : sr) {
      ShiftRegisterConfig s;
      s.type = o["type"] | "74HC595";
      s.latchPin = o["latch"] | 0;
      JsonArray pm = o["pins"].as<JsonArray>();
      for (int i = 0; i < 8 && i < static_cast<int>(pm.size()); ++i) {
        s.pinModes[i] = pm[i] | 0;
      }
      next.shiftRegisters.push_back(s);
    }
  }
#endif
  if (!pinsLocked && doc.containsKey("spi_expanders")) {
    next.spiExpanders.clear();
    JsonArray se = doc["spi_expanders"].as<JsonArray>();
    for (JsonObject o : se) {
      SpiExpanderConfig x;
      x.type = o["type"] | "";
      x.csPin = o["cs"] | 0;
      next.spiExpanders.push_back(x);
    }
  }
  if (!pinsLocked && doc.containsKey("gpio")) {
    next.gpio.clear();
    JsonArray arr = doc["gpio"].as<JsonArray>();
    for (JsonObject o : arr) {
      GpioSpec g;
      g.id = o["id"] | "";
      g.pin = o["pin"] | 0;
      g.mode = o["mode"] | "output";
      g.initial = o["initial"] | 0;
      g.expanderAddr = o["expander"] | 0;
      next.gpio.push_back(g);
    }
  }
  if (!core_->config().apply(next)) {
    server_.send(500, "application/json", "{\"error\":\"config apply failed\"}");
    return;
  }
  core_->applyGpio();
  core_->applyShift();
#if SEMA_USE_MCP23S17
  core_->applyMcp23s17();
#endif
#if SEMA_USE_PCA9685
  core_->applyPca9685();
#endif
#if SEMA_USE_PCF8574
  core_->applyPcf8574();
#endif
#if SEMA_USE_SC16IS752
  core_->applySc16is752();
#endif
#if SEMA_USE_SC18IS602B
  core_->applySc18is602b();
#endif
#if SEMA_USE_MAX14830
  core_->applyMax14830();
#endif
#if SEMA_USE_TCA9548A
  core_->applyTca9548a();
#endif
#if SEMA_USE_ADS1115
  core_->applyAds1115();
#endif
  server_.send(200, "application/json", "{\"ok\":true}");
}

void HttpServer::onConfigBuses() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"body required\"}");
    return;
  }
  DynamicJsonDocument doc(4096);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  Config next = core_->config().get();
  const bool pinsLocked = this->pinsLocked();
  if (!pinsLocked) {
    if (doc.containsKey("i2c_sda")) next.i2cSda = doc["i2c_sda"] | 21;
    if (doc.containsKey("i2c_scl")) next.i2cScl = doc["i2c_scl"] | 22;
    if (doc.containsKey("sd_cs")) next.storage.sdCsPin = doc["sd_cs"] | 4;
  }
  // `enabled` se aplica siempre (encender/apagar en runtime); los pines solo si no están bloqueados.
  if (doc.containsKey("modbus")) {
    next.modbus.enabled = doc["modbus"]["enabled"] | false;
    next.modbus.transceiver = static_cast<ModbusTransceiver>(doc["modbus"]["transceiver"] | 1);
    if (!pinsLocked) {
      next.modbus.rxPin = doc["modbus"]["rx"] | 16;
      next.modbus.txPin = doc["modbus"]["tx"] | 17;
      next.modbus.deRePin = doc["modbus"]["de_re"] | 0;
      next.modbus.uart = doc["modbus"]["uart"] | 0;
      next.modbus.uartPort = doc["modbus"]["uart_port"] | 0;
    }
  }
  if (doc.containsKey("can")) {
    next.can.enabled = doc["can"]["enabled"] | false;
    next.can.transceiver = static_cast<CanTransceiver>(doc["can"]["transceiver"] | 1);
    if (!pinsLocked) {
      next.can.txPin = doc["can"]["tx"] | 5;
      next.can.rxPin = doc["can"]["rx"] | 4;
      next.can.rsPin = doc["can"]["rs"] | 0;
    }
  }
  if (doc.containsKey("modbus_tcp")) {
    next.modbusTcp.enabled = doc["modbus_tcp"]["enabled"] | false;
    next.modbusTcp.port = doc["modbus_tcp"]["port"] | 502;
    next.modbusTcp.unitId = doc["modbus_tcp"]["unit_id"] | 1;
  }
  if (doc.containsKey("bacnet")) {
    next.bacnet.enabled = doc["bacnet"]["enabled"] | false;
    next.bacnet.deviceInstance = doc["bacnet"]["device_instance"] | 1000;
    next.bacnet.networkNumber = doc["bacnet"]["network_number"] | 0;
    next.bacnet.udpPort = doc["bacnet"]["udp_port"] | 47808;
  }
  if (doc.containsKey("mesh")) {
    next.mesh.enabled = doc["mesh"]["enabled"] | false;
    next.mesh.role = doc["mesh"]["role"] | 0;
    next.mesh.channel = doc["mesh"]["channel"] | 1;
    next.mesh.sendIntervalSec = doc["mesh"]["send_interval"] | 10;
    next.mesh.peerCount = 0;
    if (doc["mesh"].containsKey("peer_macs")) {
      JsonArray meshPeers = doc["mesh"]["peer_macs"].as<JsonArray>();
      for (JsonVariant v : meshPeers) {
        if (next.mesh.peerCount >= 16) break;
        next.mesh.peerMacs[next.mesh.peerCount++] = v.as<const char*>();
      }
    }
  }
  if (doc.containsKey("lora")) {
    next.lora.enabled = doc["lora"]["enabled"] | false;
    if (!pinsLocked) {
      next.lora.csPin = doc["lora"]["cs"] | 10;
      next.lora.rstPin = doc["lora"]["rst"] | 14;
      next.lora.dio1Pin = doc["lora"]["dio1"] | 26;
      next.lora.busyPin = doc["lora"]["busy"] | 27;
    }
  }
  if (doc.containsKey("zigbee")) {
    next.zigbee.enabled = doc["zigbee"]["enabled"] | false;
    if (!pinsLocked) {
      next.zigbee.rxPin = doc["zigbee"]["rx"] | 18;
      next.zigbee.txPin = doc["zigbee"]["tx"] | 19;
      next.zigbee.uart = doc["zigbee"]["uart"] | 0;
      next.zigbee.uartPort = doc["zigbee"]["uart_port"] | 0;
    }
  }
  if (doc.containsKey("ethernet")) {
    next.ethernet.enabled = doc["ethernet"]["enabled"] | false;
    if (!pinsLocked) {
      next.ethernet.mdcPin = doc["ethernet"]["mdc"] | 23;
      next.ethernet.mdioPin = doc["ethernet"]["mdio"] | 18;
      next.ethernet.csPin = doc["ethernet"]["cs"] | 5;
    }
  }
  if (!core_->config().apply(next)) {
    server_.send(500, "application/json", "{\"error\":\"config apply failed\"}");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
  // Reinicio limpio: Ethernet/CAN/Modbus/LoRa/Zigbee no se re-inicializan en caliente
  // de forma segura (p. ej. el driver CAN no se desinstala al apagar), así que el cambio
  // de `enabled` se aplica al reiniciar. Mismo patrón que onConfigNetwork.
  delay(300);
  ESP.restart();
}

void HttpServer::onWifiScan() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  int n = WiFi.scanNetworks();
  if (n < 0) {
    delay(200);
    n = WiFi.scanNetworks();
  }
  if (n < 0) {
    n = 0;
  }
  DynamicJsonDocument doc(8192);
  JsonArray arr = doc.createNestedArray("networks");
  for (int i = 0; i < n && i < 40; ++i) {
    JsonObject o = arr.createNestedObject();
    o["ssid"] = WiFi.SSID(i);
    o["rssi"] = WiFi.RSSI(i);
    o["secure"] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
  }
  WiFi.scanDelete();
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onApiKeys() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"body required\"}");
    return;
  }
  DynamicJsonDocument doc(1024);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const String action = doc["action"] | "";
  const String name = doc["name"] | "";
  if (action.length() == 0 || name.length() == 0) {
    server_.send(400, "application/json", "{\"error\":\"action/name required\"}");
    return;
  }

  Config next = core_->config().get();
  DynamicJsonDocument keys(1024);
  const String existing = next.security.extraKeys.length() ? next.security.extraKeys : "{}";
  if (deserializeJson(keys, existing)) {
    server_.send(500, "application/json", "{\"error\":\"extra_keys parse\"}");
    return;
  }

  String generated;
  if (action == "generate") {
    char buf[33];
    for (int i = 0; i < 16; ++i) {
      snprintf(buf + i * 2, 3, "%02x", static_cast<unsigned>(esp_random() & 0xFF));
    }
    buf[32] = 0;
    generated = String(buf);
    keys[name] = generated;
  } else if (action == "revoke") {
    keys.remove(name);
  } else {
    server_.send(400, "application/json", "{\"error\":\"unknown action\"}");
    return;
  }

  String outKeys;
  serializeJson(keys, outKeys);
  next.security.extraKeys = outKeys;
  if (!core_->config().apply(next)) {
    server_.send(500, "application/json", "{\"error\":\"config apply failed\"}");
    return;
  }

  DynamicJsonDocument resp(256);
  resp["ok"] = true;
  resp["name"] = name;
  if (generated.length()) {
    resp["key"] = generated;
  }
  String out;
  serializeJson(resp, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onConfigSystem() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"body required\"}");
    return;
  }
  DynamicJsonDocument doc(512);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  Config next = core_->config().get();
  if (doc.containsKey("timezone")) next.system.timezone = doc["timezone"] | "America/Argentina/Buenos_Aires";
  if (doc.containsKey("ntp_server")) next.system.ntpServer = doc["ntp_server"] | "pool.ntp.org";
  if (doc.containsKey("units")) next.system.units = doc["units"] | "metric";
  if (doc.containsKey("lang")) next.system.lang = doc["lang"] | "es";
  if (doc.containsKey("sd_enabled")) next.storage.sdEnabled = doc["sd_enabled"] | false;
  if (doc.containsKey("sd_cs")) next.storage.sdCsPin = doc["sd_cs"] | 4;
  if (!core_->config().apply(next)) {
    server_.send(500, "application/json", "{\"error\":\"config apply failed\"}");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
}

void HttpServer::onUpdateCheck() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  DynamicJsonDocument resp(512);
  resp["current"] = SEMA_FW_VERSION;
  resp["latest"] = "";
  resp["update"] = false;
  resp["update_channel"] = core_->config().get().system.updateChannel;
  HTTPClient http;
  WiFiClientSecure client;
  client.setInsecure();  // solo para leer la versión; el OTA real usa X-SHA256
  if (http.begin(client, "https://raw.githubusercontent.com/AlessandroKlein/SEMA/refs/heads/main/firmware_manifest.json")) {
    http.setTimeout(8000);
    const int code = http.GET();
    if (code == 200) {
      DynamicJsonDocument doc(8192);
      if (!deserializeJson(doc, http.getString())) {
        const String ver = doc["version"] | "";
        resp["latest"] = ver;
        resp["update"] = (ver.length() > 0 && ver != String(SEMA_FW_VERSION));
        resp["url"] = String("https://github.com/AlessandroKlein/SEMA/releases/tag/v") + ver;
      }
    }
    http.end();
  }
  String out;
  serializeJson(resp, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onRestart() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
  delay(100);
  ESP.restart();
}

void HttpServer::onConfigPut() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"body required\"}");
    return;
  }
  const String body = server_.arg("plain");
  String errorMsg;
  if (core_->config().applyJson(body, &errorMsg)) {
    // Re-aplica la config sin reiniciar (sensores primero, luego el resto).
    core_->applySensors();
    core_->applyRules();
    core_->applyCalibrations();
    core_->applyGpio();
    core_->applyPublishers();
    core_->applyShift();
#if SEMA_USE_MODBUS
    core_->applyModbus();
#endif
#if SEMA_USE_CAN
    core_->applyCan();
#endif
#if SEMA_USE_MODBUS_TCP
    core_->applyModbusTcp();
#endif
#if SEMA_USE_BACNET
    core_->applyBacnet();
#endif
#if SEMA_USE_MESH_ESPNOW
    core_->applyMesh();
#endif
#if SEMA_USE_LORA
    core_->applyLora();
#endif
#if SEMA_USE_ZIGBEE
    core_->applyZigbee();
#endif
#if SEMA_USE_ETHERNET
    core_->applyEthernet();
#endif
    server_.send(200, "application/json", "{\"ok\":true}");
  } else {
    DynamicJsonDocument doc(512);
    doc["error"] = "invalid config";
    if (errorMsg.length() > 0) {
      doc["detail"] = errorMsg;
    }
    String out;
    serializeJson(doc, out);
    server_.send(400, "application/json", out);
  }
}

namespace {
// Calcula el SHA-256 (32 bytes) de la partición OTA recién escrita.
bool otaPartitionSha256(uint8_t out[32]) {
  const esp_partition_t* part = esp_ota_get_next_update_partition(nullptr);
  if (part == nullptr) {
    return false;
  }
  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  if (mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0) != 0) {
    return false;
  }
  mbedtls_md_starts(&ctx);
  uint8_t buf[1024];
  for (size_t off = 0; off < part->size; off += sizeof(buf)) {
    const size_t n = (part->size - off < sizeof(buf)) ? (part->size - off) : sizeof(buf);
    if (esp_partition_read(part, off, buf, n) != ESP_OK) {
      mbedtls_md_free(&ctx);
      return false;
    }
    mbedtls_md_update(&ctx, buf, n);
  }
  mbedtls_md_finish(&ctx, out);
  mbedtls_md_free(&ctx);
  return true;
}

String toHex(const uint8_t* data, size_t len) {
  static const char* hex = "0123456789abcdef";
  String s;
  s.reserve(len * 2);
  for (size_t i = 0; i < len; ++i) {
    s += hex[(data[i] >> 4) & 0xF];
    s += hex[data[i] & 0xF];
  }
  return s;
}
}  // namespace

void HttpServer::onOtaUpload() {
  HTTPUpload& upload = server_.upload();
  if (upload.status == UPLOAD_FILE_START) {
    otaAuthorized_ = authorized();
    otaShaOk_ = true;
    otaExpectedSha_ = server_.hasHeader("X-SHA256") ? server_.header("X-SHA256") : "";
    if (!otaAuthorized_) {
      return;  // no escribir nada si no está autorizado
    }
    
    // Auto-backup antes de OTA (D-0046)
    // 1. Backup de configuración (se guarda en NVS/LittleFS automáticamente)
    
    // 2. Copiar histórico a SD si está habilitado y el backend no es SD
    // Esto asegura que el histórico sobreviva al OTA
    if (core_->history().hasStorage() && core_->config().get().storage.sdEnabled) {
      // El histórico ya se guarda en el backend configurado
      // Si el backend es LittleFS/Flash, copiar a SD para persistencia
      if (core_->history().backend() == base::HistoryStore::Backend::LittleFS ||
          core_->history().backend() == base::HistoryStore::Backend::Flash) {
        // Copiar /history.jsonl y /history.jsonl.agg de LittleFS a SD
        const char* histPath = "/history.jsonl";
        const char* aggPath = "/history.jsonl.agg";
        
        // Leer de LittleFS y escribir a SD
        if (LittleFS.begin(true)) {
          File src = LittleFS.open(histPath, "r");
          if (src && src.size() > 0) {
            File dst = SD.open(histPath, "w");
            if (dst) {
              uint8_t buf[512];
              while (src.available()) {
                size_t n = src.read(buf, sizeof(buf));
                dst.write(buf, n);
              }
              dst.close();
            }
            src.close();
          }
          
          File srcAgg = LittleFS.open(aggPath, "r");
          if (srcAgg && srcAgg.size() > 0) {
            File dstAgg = SD.open(aggPath, "w");
            if (dstAgg) {
              uint8_t buf[512];
              while (srcAgg.available()) {
                size_t n = srcAgg.read(buf, sizeof(buf));
                dstAgg.write(buf, n);
              }
              dstAgg.close();
            }
            srcAgg.close();
          }
        }
      }
    }
    
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (otaAuthorized_ &&
        Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    // Variables para verificación de firma (scope más amplio)
    uint8_t sha[32] = {0};
    bool shaComputed = false;
    
    if (otaAuthorized_) {
      Update.end(true);
      // Verificación de integridad (opcional, cabecera X-SHA256).
      if (otaExpectedSha_.length() == 64) {
        if (otaPartitionSha256(sha)) {
          otaShaOk_ = (toHex(sha, 32) == otaExpectedSha_);
          shaComputed = true;
        } else {
          otaShaOk_ = false;
        }
      }
    }
    
    // Verificación de firma OTA (opcional, si se configura otaPubKey)
    // Se espera cabecera X-Signature con firma base64
    if (otaShaOk_) {
      const String& otaPubKey = core_->config().get().security.otaPubKey;
      if (otaPubKey.length() > 0 && server_.hasHeader("X-Signature")) {
        const String signatureB64 = server_.header("X-Signature");
        // Calcular SHA si no se hizo antes
        if (!shaComputed) {
          otaPartitionSha256(sha);
        }
        // Verificar firma ECDSA/P-256 del SHA-256 de la partición
        if (!verifyOtaSignature(otaPubKey, sha, signatureB64)) {
          otaShaOk_ = false;  // Invalidar si la firma no coincide
        }
      }
    }
  }
}

void HttpServer::onOta() {
  if (!otaAuthorized_) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    otaAuthorized_ = false;
    return;
  }
  if (!otaShaOk_) {
    server_.send(400, "application/json", "{\"error\":\"sha256 mismatch\"}");
    otaAuthorized_ = false;
    return;
  }
  server_.send(200, "application/json", "{\"ok\":true}");
  delay(100);
  ESP.restart();
}

// =============================================================================
// OTA Rollback — cambia a la partición anterior (app0 <-> app1)
// =============================================================================
void HttpServer::onOtaRollback() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
  if (!running || !next) {
    server_.send(500, "application/json", "{\"error\":\"partition error\"}");
    return;
  }
  esp_err_t err = esp_ota_set_boot_partition(next);
  if (err != ESP_OK) {
    server_.send(500, "application/json", "{\"error\":\"set boot partition failed\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  doc["ok"] = true;
  doc["from"] = running->label;
  doc["to"] = next->label;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
  delay(100);
  ESP.restart();
}
// =============================================================================
// OTA Status — información de particiones OTA
// =============================================================================

void HttpServer::onOtaStatus() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
  esp_ota_img_states_t runningState = ESP_OTA_IMG_UNDEFINED;
  esp_ota_img_states_t nextState = ESP_OTA_IMG_UNDEFINED;
  if (running) esp_ota_get_state_partition(running, &runningState);
  if (next) esp_ota_get_state_partition(next, &nextState);
  
  DynamicJsonDocument doc(512);
  JsonArray parts = doc.createNestedArray("partitions");
  if (running) {
    JsonObject o = parts.createNestedObject();
    o["label"] = running->label;
    o["type"] = "app";
    o["subtype"] = running->subtype;
    o["address"] = "0x" + String(running->address, HEX);
    o["size"] = running->size;
    o["running"] = true;
    o["state"] = otaStateName(runningState);
  }
  if (next && next != running) {
    JsonObject o = parts.createNestedObject();
    o["label"] = next->label;
    o["type"] = "app";
    o["subtype"] = next->subtype;
    o["address"] = "0x" + String(next->address, HEX);
    o["size"] = next->size;
    o["running"] = false;
    o["state"] = otaStateName(nextState);
  }
  // otadata partition
  const esp_partition_t* otadata = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, nullptr);
  if (otadata) {
    JsonObject o = parts.createNestedObject();
    o["label"] = otadata->label;
    o["type"] = "data";
    o["subtype"] = "ota";
    o["address"] = "0x" + String(otadata->address, HEX);
    o["size"] = otadata->size;
    o["running"] = false;
    o["state"] = "metadata";
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

// =============================================================================
// mTLS Helpers para OTA seguro
// =============================================================================
void HttpServer::setOtaClientCert(const String& cert, const String& key) {
  otaClientCert_ = cert;
  otaClientKey_ = key;
  otaMtlsEnabled_ = (cert.length() > 0 && key.length() > 0);
}

void HttpServer::setOtaCaCert(const String& caCert) {
  otaCaCert_ = caCert;
}

void HttpServer::setOtaVerifyServer(bool verify) {
  otaVerifyServer_ = verify;
}

WiFiClientSecure HttpServer::createOtaClient() const {
  WiFiClientSecure client;
  
  if (otaMtlsEnabled_) {
    // Configurar certificado y clave del cliente para mTLS
    if (otaClientCert_.length() > 0 && otaClientKey_.length() > 0) {
      client.setCertificate(otaClientCert_.c_str());
      client.setPrivateKey(otaClientKey_.c_str());
    }
  }
  
  if (otaCaCert_.length() > 0) {
    // Configurar CA para validar servidor
    client.setCACert(otaCaCert_.c_str());
  } else if (!otaVerifyServer_) {
    // Sin CA y sin verificación = insecure (solo para desarrollo)
    client.setInsecure();
  }
  // Si otaVerifyServer_ = true y no hay CA, fallará la conexión (seguro)
  
  return client;
}

// =============================================================================
// OTA mTLS Config — configurar certificados mTLS (GET/POST)
// =============================================================================
void HttpServer::onOtaMtlsConfig() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  
  if (server_.method() == HTTP_GET) {
    // Devolver configuración actual (sin claves privadas)
    DynamicJsonDocument doc(512);
    doc["mtls_enabled"] = otaMtlsEnabled_;
    doc["verify_server"] = otaVerifyServer_;
    doc["has_client_cert"] = (otaClientCert_.length() > 0);
    doc["has_client_key"] = (otaClientKey_.length() > 0);
    doc["has_ca_cert"] = (otaCaCert_.length() > 0);
    String out;
    serializeJson(doc, out);
    server_.send(200, "application/json", out);
    return;
  }
  
  if (server_.method() == HTTP_POST) {
    if (!server_.hasArg("plain")) {
      server_.send(400, "application/json", "{\"error\":\"body required\"}");
      return;
    }
    
    DynamicJsonDocument doc(4096);
    if (deserializeJson(doc, server_.arg("plain"))) {
      server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
      return;
    }
    
    if (doc.containsKey("client_cert")) setOtaClientCert(doc["client_cert"] | "", doc["client_key"] | "");
    if (doc.containsKey("ca_cert")) setOtaCaCert(doc["ca_cert"] | "");
    if (doc.containsKey("verify_server")) setOtaVerifyServer(doc["verify_server"] | false);
    if (doc.containsKey("enabled")) {
      if (!(doc["enabled"] | false)) {
        otaMtlsEnabled_ = false;
        otaClientCert_ = "";
        otaClientKey_ = "";
        otaCaCert_ = "";
      }
    }
    
    server_.send(200, "application/json", "{\"ok\":true}");
    return;
  }
  
  server_.send(405, "application/json", "{\"error\":\"method not allowed\"}");
}

// =============================================================================
// OTA Get Binary — descargar binary compilado directamente desde el dispositivo
// =============================================================================
void HttpServer::onOtaGetBinary() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  
  // Obtener partición running actual
  const esp_partition_t* running = esp_ota_get_running_partition();
  if (!running) {
    server_.send(500, "application/json", "{\"error\":\"no running partition\"}");
    return;
  }
  
  // Verificar Range header para descarga por bloques
  size_t rangeStart = 0, rangeEnd = running->size - 1;
  bool rangeSupported = server_.hasHeader("Range");
  if (rangeSupported) {
    String rangeHeader = server_.header("Range");
    if (rangeHeader.startsWith("bytes=")) {
      String range = rangeHeader.substring(6);
      int dashIdx = range.indexOf('-');
      if (dashIdx >= 0) {
        rangeStart = range.substring(0, dashIdx).toInt();
        if (dashIdx + 1 < range.length()) {
          rangeEnd = range.substring(dashIdx + 1).toInt();
        }
      }
    }
  }
  
  size_t contentLength = rangeEnd - rangeStart + 1;
  
  // Configurar respuesta
  if (rangeSupported) {
    server_.sendHeader("Content-Range", "bytes " + String(rangeStart) + "-" + String(rangeEnd) + "/" + String(running->size));
    server_.sendHeader("Accept-Ranges", "bytes");
  }
  server_.sendHeader("Content-Length", String(contentLength));
  server_.sendHeader("Content-Type", "application/octet-stream");
  server_.sendHeader("Content-Disposition", "attachment; filename=\"sema_" + String(SEMA_FW_VERSION) + "_" + SEMA_BOARD_ID + ".bin\"");
  
  // Calcular SHA-256 del rango si se solicita
  String expectedSha = "";
  if (server_.hasArg("sha256")) {
    expectedSha = server_.arg("sha256");
  }
  
  server_.setContentLength(contentLength);
  server_.send(200, "application/octet-stream", "");
  
  // Stream del firmware desde flash
  uint8_t buffer[1024];
  size_t totalRead = 0;
  uint32_t address = running->address + rangeStart;
  
  while (totalRead < contentLength) {
    size_t toRead = min(sizeof(buffer), contentLength - totalRead);
    esp_err_t err = esp_partition_read(running, address + totalRead, buffer, toRead);
    if (err != ESP_OK) {
      break;
    }
    server_.client().write(buffer, toRead);
    totalRead += toRead;
  }
}

// =============================================================================
// OTA Check — consultar última release en GitHub
// =============================================================================
void HttpServer::onOtaCheck() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  WiFiClientSecure client = createOtaClient();
  HTTPClient http;
  http.setTimeout(10000);
  // Usar API de GitHub para obtener la última release
  String url = "https://api.github.com/repos/AlessandroKlein/SEMA/releases/latest";
  http.begin(client, url);
  http.addHeader("User-Agent", "SEMA-OTA");
  int code = http.GET();
  if (code != 200) {
    server_.send(502, "application/json", "{\"error\":\"github api failed\", \"code\":" + String(code) + "}");
    http.end();
    return;
  }
  String payload = http.getString();
  http.end();
  
  DynamicJsonDocument doc(2048);
  if (deserializeJson(doc, payload)) {
    server_.send(500, "application/json", "{\"error\":\"json parse failed\"}");
    return;
  }
  String latestVersion = doc["tag_name"] | "";
  String htmlUrl = doc["html_url"] | "";
  JsonArray assets = doc["assets"].as<JsonArray>();
  String firmwareUrl = "";
  String firmwareSha = "";
  for (JsonObject asset : assets) {
    String name = asset["name"] | "";
    if (name.endsWith("_esp32-wroom-w5500-4mb.bin") || name.endsWith("_esp32doit-devkit-v1.bin")) {
      firmwareUrl = asset["browser_download_url"] | "";
      // El SHA-256 debería estar en el nombre del asset o en un asset separado
      break;
    }
  }
  
  DynamicJsonDocument resp(1024);
  resp["current_version"] = SEMA_FW_VERSION;
  resp["latest_version"] = latestVersion;
  resp["update_available"] = (latestVersion != "" && latestVersion != "v" + String(SEMA_FW_VERSION));
  resp["html_url"] = htmlUrl;
  resp["firmware_url"] = firmwareUrl;
  resp["firmware_sha256"] = firmwareSha;
  
  String out;
  serializeJson(resp, out);
  server_.send(200, "application/json", out);
}

// =============================================================================
// OTA Download — descargar firmware desde GitHub (soporta HTTP Range para reanudación)
// =============================================================================
void HttpServer::onOtaDownload() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("url")) {
    server_.send(400, "application/json", "{\"error\":\"url required\"}");
    return;
  }
  String url = server_.arg("url");
  String expectedSha = server_.hasArg("sha256") ? server_.arg("sha256") : "";
  
  // Verificar si el cliente soporta Range (para reanudación)
  bool rangeSupported = server_.hasHeader("Range");
  size_t rangeStart = 0, rangeEnd = 0;
  if (rangeSupported) {
    String rangeHeader = server_.header("Range");
    // Formato: "bytes=START-END" o "bytes=START-"
    if (rangeHeader.startsWith("bytes=")) {
      String range = rangeHeader.substring(6);
      int dashIdx = range.indexOf('-');
      if (dashIdx >= 0) {
        rangeStart = range.substring(0, dashIdx).toInt();
        if (dashIdx + 1 < range.length()) {
          rangeEnd = range.substring(dashIdx + 1).toInt();
        }
      }
    }
  }
  
  WiFiClientSecure client = createOtaClient();
  HTTPClient http;
  http.setTimeout(30000);
  http.begin(client, url);
  if (rangeSupported && rangeStart > 0) {
    http.addHeader("Range", "bytes=" + String(rangeStart) + "-");
  }
  int code = http.GET();
  if (code != 200 && code != 206) {
    server_.send(502, "application/json", "{\"error\":\"download failed\", \"code\":" + String(code) + "}");
    http.end();
    return;
  }
  
  // Verificar Content-Length
  int contentLength = http.getSize();
  if (contentLength <= 0) {
    server_.send(502, "application/json", "{\"error\":\"invalid content length\"}");
    http.end();
    return;
  }
  
  // Configurar respuesta con headers para Range
  if (code == 206) {
    server_.sendHeader("Content-Range", "bytes " + String(rangeStart) + "-" + String(rangeStart + contentLength - 1) + "/" + String(rangeStart + contentLength));
    server_.sendHeader("Accept-Ranges", "bytes");
  }
  server_.sendHeader("Content-Length", String(contentLength));
  server_.sendHeader("Content-Type", "application/octet-stream");
  server_.sendHeader("Content-Disposition", "attachment; filename=\"firmware.bin\"");
  if (!expectedSha.isEmpty()) {
    server_.sendHeader("X-SHA256", expectedSha);
  }
  
  // Stream del firmware a la respuesta HTTP (chunked para archivos grandes)
  WiFiClient& stream = http.getStream();
  server_.setContentLength(contentLength);
  server_.send(200, "application/octet-stream", "");
  
  uint8_t buffer[1024];
  size_t totalRead = 0;
  while (stream.connected() && totalRead < contentLength) {
    size_t available = stream.available();
    if (available > 0) {
      size_t toRead = min(available, sizeof(buffer));
      size_t read = stream.readBytes(buffer, toRead);
      server_.client().write(buffer, read);
      totalRead += read;
    } else {
      delay(1);
    }
  }
  http.end();
}

void HttpServer::onCapabilities() {
  DynamicJsonDocument doc(1024);
  JsonArray arr = doc.createNestedArray("capabilities");
  CapabilityManager& caps = core_->capabilities();
  for (uint8_t i = 0; i < static_cast<uint8_t>(Capability::Count); ++i) {
    const Capability c = static_cast<Capability>(i);
    if (caps.has(c)) {
      arr.add(capabilityName(c));
    }
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onNetwork() {
  DynamicJsonDocument doc(384);
  doc["mode"] = core_->wifi().isAp() ? "AP" : "STA";
  doc["connected"] = core_->wifi().connected();
  doc["ip"] = core_->wifi().localIP();
  doc["rssi"] = core_->wifi().rssi();
#if SEMA_USE_ETHERNET
  doc["ethernet"]["enabled"] = core_->ethernet().enabled();
  doc["ethernet"]["connected"] = core_->ethernet().connected();
  doc["ethernet"]["ip"] = core_->ethernet().localIP();
#endif
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onEnergy() {
  DynamicJsonDocument doc(256);
  doc["profile"] = energyProfileName(core_->power().profile());
  doc["wake_reason"] = core_->power().wakeReason();
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onDiagnostics() {
  DynamicJsonDocument doc(1024);
  doc["firmware"] = SEMA_FW_VERSION;
  doc["hw"] = SEMA_HW_VERSION;
  doc["uptime_s"] = millis() / 1000;
  doc["free_heap"] = ESP.getFreeHeap();
  doc["reset_reason"] = static_cast<int>(esp_reset_reason());
  doc["health"] = core_->health().status();
  doc["history"]["entries"] = core_->history().count();
  doc["history"]["max"] = core_->history().maxEntries();
  doc["history"]["status"] = core_->history().status();
  doc["tasks"] = core_->scheduler().count();
  doc["modules"] = core_->modules().count();
  doc["events"] = core_->eventLog().events().size();

  doc.createNestedArray("i2c_devices");  // inyectado por el dominio vía hook si aplica

  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onForecast() {
  if (coreHooks().forecastJson) {
    server_.send(200, "application/json", coreHooks().forecastJson());
    return;
  }
  server_.send(200, "application/json", "{\"predictions\":[]}");
}

void HttpServer::onSensors() {
  const bool imperial = (core_->config().get().system.units == "imperial");
  if (coreHooks().sensorsJson) {
    server_.send(200, "application/json", coreHooks().sensorsJson(*core_, imperial));
    return;
  }

  // Fallback genérico: catálogo + mediciones crudas (sin derivadas ni conversión
  // de unidades, que son responsabilidad del dominio).
  DynamicJsonDocument doc(4096);
  JsonArray catalog = doc.createNestedArray("catalog");
  std::vector<SensorInfo> info;
  core_->sensors().describe(info);
  for (const SensorInfo& s : info) {
    JsonObject o = catalog.createNestedObject();
    o["id"] = s.id;
    o["model"] = s.model;
    o["interface"] = s.interface;
    o["healthy"] = s.healthy;
  }
  JsonArray arr = doc.createNestedArray("measurements");
  for (const Measurement& m : core_->sensors().measurements()) {
    JsonObject o = arr.createNestedObject();
    o["sensor_id"] = m.sensorId;
    o["channel_id"] = m.channelId;
    o["measurement"] = m.measurement;
    o["value"] = m.value;
    o["unit"] = m.unit;
    o["quality"] = qualityName(m.quality);
    o["sequence"] = m.sequence;
  }
  doc["units"] = core_->config().get().system.units;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onWindNorth() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  int status = 501;
  String body = "{\"error\":\"not supported\"}";
  if (coreHooks().windNorthJson) {
    body = coreHooks().windNorthJson(*core_, status);
  }
  server_.send(status, "application/json", body);
}

void HttpServer::onWindResistors() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  int status = 501;
  String body = "{\"error\":\"not supported\"}";
  if (coreHooks().windResistorsJson) {
    body = coreHooks().windResistorsJson(*core_, server_.arg("plain"), status);
  }
  server_.send(status, "application/json", body);
}

void HttpServer::onHistory() {
  size_t limit = 50;
  if (server_.hasArg("limit")) {
    const long l = server_.arg("limit").toInt();
    if (l > 0 && l <= 3000) {
      limit = static_cast<size_t>(l);
    }
  }
  const String format = server_.hasArg("format") ? server_.arg("format") : "json";

#if SEMA_DEMO
  // Histórico ficticio para las gráficas en modo demo.
  {
    const uint32_t now = nowEpoch();
    const char* meas[] = {"temperature", "humidity", "pressure", "light", "co2", "pm25", "uvi", "wind_speed"};
    const char* sens[] = {"ext", "ext", "ext", "uv", "co2", "pm", "uv", "wind"};
    const float base[] = {23.0f, 60.0f, 1013.0f, 5000.0f, 600.0f, 15.0f, 4.0f, 6.0f};
    const float amp[] = {5.0f, 15.0f, 5.0f, 4000.0f, 150.0f, 8.0f, 3.0f, 4.0f};
    DynamicJsonDocument doc(8192);
    JsonArray arr = doc.createNestedArray("history");
    const int samples = 40;
    for (int i = 0; i < 8; ++i) {
      for (int j = 0; j < samples; ++j) {
        const uint32_t ts = now - static_cast<uint32_t>(samples - j) * 90;
        JsonObject o = arr.createNestedObject();
        o["ts"] = ts;
        o["sensor"] = sens[i];
        o["channel"] = "0";
        o["measurement"] = meas[i];
        o["value"] = base[i] + amp[i] * sinf(static_cast<float>(j) / samples * 6.28318f + i);
        o["unit"] = "";
        o["quality"] = "VALID";
        o["seq"] = j;
      }
    }
    String out;
    serializeJson(doc, out);
    server_.send(200, "application/json", out);
    return;
  }
#endif

  std::deque<Measurement> items;
  const String series = server_.hasArg("series") ? server_.arg("series") : "recent";
  if (series == "aggregated") {
    core_->history().readAggregated(items, limit);
  } else {
    core_->history().readRecent(items, limit);
  }

  if (format == "csv") {
    // Export CSV (descarga del histórico).
    String csv;
    csv.reserve(items.size() * 64 + 64);
    csv += "ts,sensor,channel,measurement,value,unit,quality,seq\n";
    for (const Measurement& m : items) {
      csv += String(m.timestamp) + "," + m.sensorId + "," + m.channelId + "," +
             m.measurement + "," + String(m.value, 4) + "," + m.unit + "," +
             qualityName(m.quality) + "," + String(m.sequence) + "\n";
    }
    server_.sendHeader("Content-Disposition",
                       "attachment; filename=sema_history.csv");
    server_.send(200, "text/csv", csv);
    return;
  }

  DynamicJsonDocument doc(16384);
  JsonArray arr = doc.createNestedArray("history");
  for (const Measurement& m : items) {
    JsonObject o = arr.createNestedObject();
    o["ts"] = m.timestamp;
    o["sensor"] = m.sensorId;
    o["channel"] = m.channelId;
    o["measurement"] = m.measurement;
    o["value"] = m.value;
    o["unit"] = m.unit;
    o["quality"] = qualityName(m.quality);
    o["seq"] = m.sequence;
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onEvents() {
  DynamicJsonDocument doc(8192);
  JsonArray arr = doc.createNestedArray("events");
  for (const Event& e : core_->eventLog().events()) {
    JsonObject o = arr.createNestedObject();
    o["ts"] = e.timestampMs;
    o["type"] = eventTypeName(e.type);
    o["source"] = e.source;
    o["rule"] = e.correlationId;
    o["severity"] = severityName(e.severity);
    o["value"] = e.value;
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onAlarms() {
  DynamicJsonDocument doc(8192);
  JsonArray arr = doc.createNestedArray("alarms");
  for (const Event& e : core_->eventLog().events()) {
    if (e.type != EventType::Alarm) {
      continue;
    }
    JsonObject o = arr.createNestedObject();
    o["ts"] = e.timestampMs;
    o["source"] = e.source;
    o["rule"] = e.correlationId;
    o["severity"] = severityName(e.severity);
    o["value"] = e.value;
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onGpio() {
  DynamicJsonDocument doc(1024);
  JsonArray arr = doc.createNestedArray("gpio");
  const GpioManager& gpio = core_->gpio();
  for (const GpioSpec& s : gpio.specs()) {
    JsonObject o = arr.createNestedObject();
    o["id"] = s.id;
    o["pin"] = s.pin;
    o["mode"] = s.mode;
    o["value"] = gpio.read(s.pin);
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onGpioWrite() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint8_t pin = doc["pin"] | 0;
  const int value = doc["value"] | 0;
  core_->gpio().write(pin, value);
  server_.send(200, "application/json", "{\"ok\":true}");
}

void HttpServer::onShift() {
  DynamicJsonDocument doc(256);
  doc["value"] = core_->shift().readByte();
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onShiftWrite() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint8_t value = doc["value"] | 0;
  core_->shift().writeByte(value);
  server_.send(200, "application/json", "{\"ok\":true}");
}

#if SEMA_USE_MCP23S17
void HttpServer::onMcp23s17() {
  DynamicJsonDocument doc(1024);
  JsonArray arr = doc.createNestedArray("pins");
  for (uint8_t i = 0; i < 16; ++i) {
    JsonObject o = arr.createNestedObject();
    o["pin"] = i;
    o["mode"] = core_->mcp23s17().config().pinModes[i];
    o["value"] = core_->mcp23s17().digitalRead(i);
  }
  doc["ready"] = core_->mcp23s17().ready();
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onMcp23s17Write() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint8_t pin = doc["pin"] | 0;
  const int value = doc["value"] | 0;
  core_->mcp23s17().digitalWrite(pin, value);
  server_.send(200, "application/json", "{\"ok\":true}");
}
#endif

#if SEMA_USE_PCA9685
void HttpServer::onPca9685() {
  DynamicJsonDocument doc(1024);
  JsonArray arr = doc.createNestedArray("channels");
  for (uint8_t i = 0; i < 16; ++i) {
    arr.add(core_->pca9685().config().channels[i]);
  }
  doc["ready"] = core_->pca9685().ready();
  doc["frequency"] = core_->pca9685().config().frequency;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onPca9685Write() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint8_t channel = doc["channel"] | 0;
  const uint16_t value = doc["value"] | 0;
  core_->pca9685().setChannel(channel, value);
  server_.send(200, "application/json", "{\"ok\":true}");
}
#endif

#if SEMA_USE_PCF8574
void HttpServer::onPcf8574() {
  DynamicJsonDocument doc(1024);
  JsonArray arr = doc.createNestedArray("pins");
  const uint8_t n = core_->pcf8574().pinCount();
  for (uint8_t i = 0; i < n; ++i) {
    JsonObject o = arr.createNestedObject();
    o["pin"] = i;
    o["mode"] = core_->pcf8574().config().pinModes[i];
    o["value"] = core_->pcf8574().digitalRead(i);
  }
  doc["ready"] = core_->pcf8574().ready();
  doc["type"] = core_->pcf8574().config().type;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onPcf8574Write() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint8_t pin = doc["pin"] | 0;
  const int value = doc["value"] | 0;
  core_->pcf8574().digitalWrite(pin, value);
  server_.send(200, "application/json", "{\"ok\":true}");
}
#endif

#if SEMA_USE_SC16IS752
void HttpServer::onSc16is752() {
  DynamicJsonDocument doc(512);
  doc["ready"] = core_->sc16is752().ready();
  doc["address"] = core_->sc16is752().config().address;
  doc["baudrate"] = core_->sc16is752().config().baudrate;
  doc["available_a"] = core_->sc16is752().available(0);  // canal A
  doc["available_b"] = core_->sc16is752().available(1);  // canal B
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onSc16is752Write() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(512);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint8_t channel = doc["channel"] | 0;
  uint8_t buf[64];
  size_t n = 0;
  JsonArray arr = doc["data"].as<JsonArray>();
  for (JsonVariant v : arr) {
    if (n >= sizeof(buf)) {
      break;
    }
    buf[n++] = v.as<uint8_t>();
  }
  core_->sc16is752().write(channel, buf, n);
  server_.send(200, "application/json", "{\"ok\":true}");
}
#endif

#if SEMA_USE_SC18IS602B
void HttpServer::onSc18is602b() {
  DynamicJsonDocument doc(512);
  doc["ready"] = core_->sc18is602b().ready();
  doc["address"] = core_->sc18is602b().config().address;
  doc["spi_clock"] = core_->sc18is602b().config().spiClock;
  doc["spi_mode"] = core_->sc18is602b().config().spiMode;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onSc18is602bWrite() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint8_t slave = doc["slave"] | 0;
  const uint8_t value = doc["value"] | 0;
  uint8_t rx = 0;
  core_->sc18is602b().spiTransfer(slave, &value, 1, &rx);
  DynamicJsonDocument out(128);
  out["rx"] = rx;
  String s;
  serializeJson(out, s);
  server_.send(200, "application/json", s);
}
#endif

#if SEMA_USE_TCA9548A
void HttpServer::onTca9548a() {
  DynamicJsonDocument doc(512);
  doc["ready"] = core_->tca9548a().ready();
  doc["address"] = core_->tca9548a().config().address;
  doc["active_channel"] = core_->tca9548a().config().activeChannel;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onTca9548aWrite() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint8_t channel = doc["channel"] | 0;
  core_->tca9548a().selectChannel(channel);
  server_.send(200, "application/json", "{\"ok\":true}");
}
#endif

#if SEMA_USE_ADS1115
void HttpServer::onAds1115() {
  DynamicJsonDocument doc(512);
  doc["ready"] = core_->ads1115().ready();
  doc["address"] = core_->ads1115().config().address;
  JsonArray arr = doc.createNestedArray("readings");
  for (uint8_t i = 0; i < 4; ++i) {
    arr.add(core_->ads1115().readChannel(i));
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onAds1115Write() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint8_t channel = doc["channel"] | 0;
  DynamicJsonDocument out(128);
  out["raw"] = core_->ads1115().readChannel(channel);
  String s;
  serializeJson(out, s);
  server_.send(200, "application/json", s);
}
#endif

#if SEMA_USE_MODBUS
void HttpServer::onModbus() {
  const uint8_t result = core_->modbus().read();
  DynamicJsonDocument doc(1024);
  doc["ready"] = core_->modbus().ready();
  doc["result"] = result;
  JsonArray arr = doc.createNestedArray("values");
  for (uint16_t v : core_->modbus().values()) {
    arr.add(v);
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}
#endif

#if SEMA_USE_MODBUS_TCP
void HttpServer::onModbusTcp() {
  DynamicJsonDocument doc(512);
  doc["ready"] = core_->modbusTcp().ready();
  doc["enabled"] = core_->config().get().modbusTcp.enabled;
  doc["port"] = core_->config().get().modbusTcp.port;
  doc["unit_id"] = core_->config().get().modbusTcp.unitId;
  doc["holding_count"] = ModbusTcpManager::kHoldingCount;
  doc["coil_count"] = ModbusTcpManager::kCoilCount;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}
#endif

#if SEMA_USE_BACNET
void HttpServer::onBacnet() {
  DynamicJsonDocument doc(512);
  doc["ready"] = core_->bacnet().ready();
  doc["enabled"] = core_->config().get().bacnet.enabled;
  doc["device_instance"] = core_->config().get().bacnet.deviceInstance;
  doc["network_number"] = core_->config().get().bacnet.networkNumber;
  doc["udp_port"] = core_->config().get().bacnet.udpPort;
  doc["analog_count"] = BacnetManager::kMaxAnalog;
  doc["binary_count"] = BacnetManager::kMaxBinary;
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}
#endif

#if SEMA_USE_MESH_ESPNOW
void HttpServer::onMesh() {
  DynamicJsonDocument doc(512);
  core_->mesh().statusJson(doc);
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}
#endif

#if SEMA_USE_CAN
void HttpServer::onCan() {
  uint32_t id = 0;
  uint8_t dlc = 0;
  bool extd = false;
  uint8_t data[8] = {0};
  const bool got = core_->can().receive(id, data, dlc, extd);

  DynamicJsonDocument doc(256);
  doc["ready"] = core_->can().ready();
  doc["received"] = got;
  if (got) {
    doc["id"] = id;
    doc["extd"] = extd;
    JsonArray arr = doc.createNestedArray("data");
    for (uint8_t i = 0; i < dlc; ++i) {
      arr.add(data[i]);
    }
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onCanWrite() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint32_t id = doc["id"] | 0;
  const bool extd = doc["extd"] | false;
  uint8_t data[8] = {0};
  uint8_t dlc = 0;
  JsonArray arr = doc["data"].as<JsonArray>();
  for (JsonVariant v : arr) {
    if (dlc >= 8) break;
    data[dlc++] = v.as<uint8_t>();
  }
  const bool ok = core_->can().send(id, data, dlc, extd);
  server_.send(ok ? 200 : 500, "application/json",
               ok ? "{\"ok\":true}" : "{\"error\":\"send failed\"}");
}
#endif

#if SEMA_USE_LORA
void HttpServer::onLora() {
  uint8_t buf[64] = {0};
  const uint8_t n = core_->lora().receive(buf, sizeof(buf));

  DynamicJsonDocument doc(512);
  doc["ready"] = core_->lora().ready();
  doc["received"] = n > 0;
  if (n > 0) {
    JsonArray arr = doc.createNestedArray("data");
    for (uint8_t i = 0; i < n; ++i) {
      arr.add(buf[i]);
    }
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onLoraWrite() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  uint8_t buf[64] = {0};
  uint8_t len = 0;
  JsonArray arr = doc["data"].as<JsonArray>();
  for (JsonVariant v : arr) {
    if (len >= sizeof(buf)) break;
    buf[len++] = v.as<uint8_t>();
  }
  const bool ok = core_->lora().send(buf, len);
  server_.send(ok ? 200 : 500, "application/json",
               ok ? "{\"ok\":true}" : "{\"error\":\"send failed\"}");
}
#endif

#if SEMA_USE_ZIGBEE
void HttpServer::onZigbee() {
  uint8_t buf[128] = {0};
  uint8_t len = 0;
  if (core_->zigbee().available()) {
    core_->zigbee().takeMessage(buf, sizeof(buf), len);
  }

  DynamicJsonDocument doc(512);
  doc["ready"] = core_->zigbee().ready();
  doc["received"] = len > 0;
  doc["src"] = core_->zigbee().lastSrc();
  if (len > 0) {
    JsonArray arr = doc.createNestedArray("data");
    for (uint8_t i = 0; i < len; ++i) {
      arr.add(buf[i]);
    }
  }
  String out;
  serializeJson(doc, out);
  server_.send(200, "application/json", out);
}

void HttpServer::onZigbeeWrite() {
  if (!webAuthed()) {
    server_.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }
  if (!server_.hasArg("plain")) {
    server_.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, server_.arg("plain"))) {
    server_.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }
  const uint16_t destination = doc["destination"] | 0;
  uint8_t buf[110] = {0};
  uint8_t len = 0;
  JsonArray arr = doc["data"].as<JsonArray>();
  for (JsonVariant v : arr) {
    if (len >= sizeof(buf)) break;
    buf[len++] = v.as<uint8_t>();
  }
  const bool ok = core_->zigbee().send(destination, buf, len);
  server_.send(ok ? 200 : 500, "application/json",
               ok ? "{\"ok\":true}" : "{\"error\":\"send failed\"}");
}
#endif

void HttpServer::onNotFound() {
  server_.send(404, "application/json", "{\"error\":\"not found\"}");
}

// =============================================================================
// OTA State Name helper
// =============================================================================
const char* otaStateName(esp_ota_img_states_t state) {
  switch (state) {
    case ESP_OTA_IMG_NEW: return "NEW";
    case ESP_OTA_IMG_PENDING_VERIFY: return "PENDING_VERIFY";
    case ESP_OTA_IMG_VALID: return "VALID";
    case ESP_OTA_IMG_INVALID: return "INVALID";
    case ESP_OTA_IMG_ABORTED: return "ABORTED";
    case ESP_OTA_IMG_UNDEFINED: return "UNDEFINED";
    default: return "UNKNOWN";
  }
}

}  // namespace base

#endif  // SEMA_USE_WEB
