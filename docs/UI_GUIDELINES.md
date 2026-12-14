# UI GUIDELINES BASE — Guías de Interfaz ESP32-Base

> **Versión:** 1.0 | **Fecha:** 2026-12-12 | **Estado:** Base para proyectos derivados
> **Origen:** ESP32-Base `docs/UI_GUIDELINES.md`

---

## 1. Principios de Diseño

| Principio | Descripción |
|-----------|-------------|
| **Dark First** | OLED `#0b0e14` por defecto; light opcional |
| **Funcional sobre decorativo** | Cada elemento tiene propósito; nada "bonito" sin utilidad |
| **Responsive nativo** | Mobile-first: 1 col → 6 col → 12 col |
| **Accesibilidad AA** | Contraste, focus visible, ARIA, touch targets 44px |
| **Zero JS framework** | Vanilla ES6 modules, sin dependencias externas |
| **PROGMEM only** | Assets en flash, zero heap en runtime |

---

## 2. Estructura de Páginas (Dashboard)

```
┌────────────────────────────────────────────────────────────┐
│  Header: Logo | Tema | Idioma | Usuario | Salir           │
├──────────────┬─────────────────────────────────────────────┤
│  Sidebar     │  Main Content (Grid 12-col)                 │
│  (nav tabs)  │  ┌──────────────────────────────────────┐  │
│              │  │ Status Cards (uptime, heap, WiFi)    │  │
│  • Dashboard │  ├──────────────────────────────────────┤  │
│  • Sensores  │  │ Sensor Cards Grid (responsive)       │  │
│  • Eventos   │  ├──────────────────────────────────────┤  │
│  • Red       │  │ Forecast / Derivadas / Diagnostics   │  │
│  • Config    │  └──────────────────────────────────────┘  │
│  • Seguridad │                                              │
│  • Sistema   │                                              │
└──────────────┴─────────────────────────────────────────────┘
```

---

## 3. Navegación (Sidebar)

- **Tabs verticales** con icono + label
- **Estado activo:** `border-left: 3px solid var(--acc)`
- **Badge notificaciones:** Eventos/alarmas no leídos
- **Colapsable** en móvil (`< 640px` → drawer)

---

## 4. Sensor Cards (Grid)

```html
<div class="sensor-card valid">
  <div class="sensor-header">
    <span class="sensor-icon" aria-hidden="true">🌡</span>
    <div class="sensor-meta">
      <span class="sensor-id">BME280</span>
      <span class="sensor-channel">Temperatura</span>
    </div>
  </div>
  <div class="sensor-body">
    <span class="sensor-value">24.7</span>
    <span class="sensor-unit">°C</span>
  </div>
  <div class="sensor-footer">
    <span class="sensor-quality valid" aria-label="Válido">●</span>
    <span class="sensor-sequence">#12345</span>
    <span class="sensor-time">hace 5s</span>
  </div>
</div>
```

**Estados de calidad:**
- `valid` → `--ok` (verde)
- `stale` → `--warn` (ámbar)
- `invalid` → `--err` (rojo)

**Responsive:** `grid-template-columns: repeat(auto-fill, minmax(180px, 1fr))`

---

## 5. Formularios de Configuración

### 5.1 Secciones agrupadas
```html
<fieldset class="config-section">
  <legend>Red WiFi</legend>
  <div class="field-group">
    <label for="wifi_ssid">SSID</label>
    <input type="text" id="wifi_ssid" name="wifi_ssid" autocomplete="off">
  </div>
  <div class="field-group">
    <label for="wifi_pass">Contraseña</label>
    <input type="password" id="wifi_pass" name="wifi_pass" autocomplete="current-password">
  </div>
</fieldset>
```

### 5.2 Validación inline
- **Verde** (`--ok`): válido al perder foco
- **Rojo** (`--err`): inválido con mensaje `aria-describedby`
- **Submit deshabilitado** hasta que todo válido

### 5.3 Pin Config (cuando `BASE_PINS_FROM_FILE=0`)
- **Selector visual** por interfaz (I2C, SPI, UART, ADC, PCNT, OneWire)
- **Validación colisiones** en cliente + servidor (`#error` en compile-time)
- **Solo pines válidos** mostrados según `BASE_*_PINS` del `HwProfile.hpp`

---

## 6. Estados de Carga y Error

| Estado | UI |
|--------|----|
| **Cargando** | Skeleton cards (shimmer) + `aria-busy="true"` |
| **Error red** | Toast `--err` + botón "Reintentar" |
| **Sin sensores** | Empty state ilustración + "Conecta sensores y recarga" |
| **OTA en progreso** | Modal con barra progreso + "NO APAGAR" |
| **Sin sesión** | Overlay login + dashboard solo lectura |

---

## 7. WebSocket Live Updates

```js
// Conexión automática con reconexión exponencial
const ws = new WebSocket(`ws://${location.host}/ws`);
ws.onmessage = (e) => {
  const msg = JSON.parse(e.data);
  if (msg.type === 'measurements') renderSensors(msg.data);
  if (msg.type === 'events') prependEvent(msg.data);
  if (msg.type === 'status') updateStatus(msg.data);
};
```

- **Heartbeat:** Ping cada 30s, reconexión si 2 fallos
- **Backoff:** 1s, 2s, 4s, 8s, 16s, 30s (max)

---

## 8. Tema (Dark/Light)

```js
// Toggle persistente
function toggleTheme() {
  document.body.classList.toggle('light');
  localStorage.setItem('sema_theme', document.body.classList.contains('light') ? 'light' : 'dark');
}
// Aplicar al cargar
if (localStorage.getItem('sema_theme') === 'light') document.body.classList.add('light');
```

**CSS Variables:** Todas las referencias a colores usan `var(--token)` — cambiar tema = cambiar variables root.

---

## 9. Internacionalización (i18n)

```html
<!-- Marcado en HTML -->
<h1 data-i18n="dashboard">Dashboard</h1>
<button data-i18n="save">Guardar</button>

<!-- JS -->
const I18N = {
  es: { dashboard: 'Dashboard', save: 'Guardar', ... },
  en: { dashboard: 'Dashboard', save: 'Save', ... }
};
function applyLang(lang) {
  document.querySelectorAll('[data-i18n]').forEach(el => {
    const key = el.getAttribute('data-i18n');
    if (I18N[lang]?.[key]) el.textContent = I18N[lang][key];
  });
  localStorage.setItem('sema_lang', lang);
}
```

---

## 10. Accesibilidad (WCAG 2.1 AA)

| Requisito | Implementación |
|-----------|----------------|
| **Contraste texto** | `--fg`/`--bg` = 15.8:1; `--fg-muted`/`--bg` = 7.2:1 |
| **Focus visible** | `:focus-visible { outline: 2px solid var(--acc); outline-offset: 2px; }` |
| **Touch targets** | `min-height: 44px; min-width: 44px` en botones/inputs |
| **ARIA live** | `aria-live="polite"` en valores de sensores que actualizan |
| **Labels** | Todo `<input>` tiene `<label for="id">` asociado |
| **Reduced motion** | `@media (prefers-reduced-motion: reduce) { * { animation: none !important; } }` |
| **Semántica** | `<nav>`, `<main>`, `<section>`, `<fieldset>`, `<legend>` |

---

## 11. Rendimiento en ESP32

| Métrica | Target |
|---------|--------|
| **HTML gzipped** | < 80 KB |
| **JS gzipped** | < 40 KB |
| **CSS gzipped** | < 15 KB |
| **Heap en serve** | < 5 KB (PROGMEM only) |
| **Tiempo first paint** | < 200 ms en ESP32 @ 240 MHz |

**Técnicas:**
- `PROGMEM` + `Content-Encoding: gzip` para todos los assets
- `html-minifier` + `cleancss -O2` + `terser` en build
- Inline critical CSS en `<head>`, defer non-critical
- WebSocket sobre HTTP upgrade (sin polling)

---

## 12. Páginas Específicas del Dashboard

| Página | Ruta | Contenido clave |
|--------|------|-----------------|
| **Dashboard** | `/` | Status cards, sensor grid, forecast, diagnostics |
| **Sensores** | `/sensors` | Catálogo completo, configuración, calibración |
| **Eventos** | `/events` | Log alarmas/eventos, filtros, export CSV |
| **Red** | `/config/network` | WiFi scan, Ethernet, mDNS, MQTT |
| **Seguridad** | `/config/security` | API keys, RBAC, OTA keys, mTLS |
| **Sistema** | `/config/system` | NTP, hostname, OTA check, backup/restore |
| **Veleta** | `/config/wind` | Norte magnético, resistencias, calibración |

---

## 13. Uso en Proyectos Derivados

```bash
# Copiar base
cp ESP32-Base/docs/UI_GUIDELINES_BASE.md docs/UI_GUIDELINES.md

# Adaptar:
# 1. Colores de marca (--acc, --ok, --err, --warn)
# 2. Iconos de sensores específicos del dominio
# 3. Páginas de config propias del dominio
# 4. Textos i18n del dominio
```

---

**FIN — Copiar y adaptar. La estructura y principios son inmutables.**