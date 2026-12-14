# DESIGN SYSTEM BASE — Sistema Visual ESP32-Base

> **Versión:** 1.0 | **Fecha:** 2026-12-12 | **Estado:** Base para proyectos derivados
> **Origen:** ESP32-Base `docs/DESIGN_SYSTEM.md`

---

## 1. Paleta de Colores (Dark OLED First)

| Token | Dark (OLED) | Light | Uso |
|-------|-------------|-------|-----|
| `--bg` | `#0b0e14` | `#f4f6fb` | Fondo principal |
| `--bg-elevated` | `#151b26` | `#ffffff` | Tarjetas, modales |
| `--bg-hover` | `#1e293b` | `#eef2f7` | Hover tarjetas |
| `--border` | `#263043` | `#d9dee8` | Bordes, divisores |
| `--fg` | `#f1f5f9` | `#1f2733` | Texto principal |
| `--fg-muted` | `#94a3b8` | `#5b6673` | Texto secundario |
| `--fg-subtle` | `#64748b` | `#8b98a9` | Texto desactivado |
| `--acc` | `#06b6d4` | `#0891b2` | **Acento principal (Teal)** |
| `--acc-hover` | `#22d3ee` | `#0e7490` | Hover acento |
| `--acc-soft` | `rgba(6,182,212,0.12)` | `rgba(8,145,178,0.12)` | Fondos acento |
| `--ok` | `#10b981` | `#059669` | Éxito, válido |
| `--ok-soft` | `rgba(16,185,129,0.12)` | `rgba(5,150,105,0.12)` | |
| `--err` | `#ef4444` | `#dc2626` | Error, crítico |
| `--err-soft` | `rgba(239,68,68,0.12)` | `rgba(220,38,38,0.12)` | |
| `--warn` | `#f59e0b` | `#d97706` | Advertencia |
| `--warn-soft` | `rgba(245,158,11,0.12)` | `rgba(217,119,6,0.12)` | |

**Regla:** Dark es el default. Light solo si `localStorage.getItem('sema_theme') === 'light'`.

---

## 2. Tipografía

| Uso | Stack |
|-----|-------|
| **UI / Texto** | `system-ui, -apple-system, "Segoe UI", Roboto, "Helvetica Neue", sans-serif` |
| **Mono / Código / Valores** | `"SF Mono", "Fira Code", "JetBrains Mono", Menlo, Consolas, monospace` |
| **Escalera** | `clamp(0.875rem, 0.85rem + 0.15vw, 1rem)` base; `1.25rem` h1, `1.125rem` h2, `1rem` h3 |

---

## 3. Espaciado Sistemático (Base 4px)

| Token | Valor | Uso |
|-------|-------|-----|
| `--space-1` | `4px` | Micro-gaps, iconos inline |
| `--space-2` | `8px` | Padding interno chico, gap items |
| `--space-3` | `12px` | Padding medio, gap grupos |
| `--space-4` | `16px` | **Padding estándar tarjetas** |
| `--space-5` | `20px` | Padding generoso |
| `--space-6` | `24px` | Gap secciones, margin vertical |
| `--space-8` | `32px` | Separación mayor |

**Regla:** Solo múltiplos de 4px. No inventar valores arbitrarios.

---

## 4. Radio y Sombras

| Token | Valor |
|-------|-------|
| `--radius-sm` | `8px` |
| `--radius` | `12px` (estándar tarjetas) |
| `--radius-lg` | `16px` (modales) |
| `--shadow-sm` | `0 1px 2px rgba(0,0,0,0.3)` |
| `--shadow` | `0 4px 12px rgba(0,0,0,0.35)` |
| `--shadow-lg` | `0 12px 28px rgba(0,0,0,0.4)` |

---

## 5. Grid Responsivo (12 columnas)

```css
.grid {
  display: grid;
  grid-template-columns: repeat(12, 1fr);
  gap: var(--space-4);
}
@media (max-width: 1024px) { .grid { grid-template-columns: repeat(6, 1fr); } }
@media (max-width: 640px) { .grid { grid-template-columns: 1fr; } }
```

**Clases helper:** `.col-12`, `.col-6`, `.col-4`, `.col-3`, `.col-2`, `.col-1`

---

## 6. Componentes Base

### 6.1 Tarjeta (Card)
```html
<div class="card">
  <div class="card-header">Título</div>
  <div class="card-body">Contenido</div>
  <div class="card-footer">Acciones</div>
</div>
```
```css
.card { background: var(--bg-elevated); border: 1px solid var(--border);
  border-radius: var(--radius); padding: var(--space-4); }
.card:hover { background: var(--bg-hover); }
```

### 6.2 Sensor Card (Dashboard)
```html
<div class="sensor-card valid">
  <div class="sensor-icon">🌡</div>
  <div class="sensor-meta">
    <span class="sensor-id">BME280</span>
    <span class="sensor-channel">Temperatura</span>
  </div>
  <div class="sensor-value">24.7</div>
  <div class="sensor-unit">°C</div>
  <div class="sensor-quality valid">●</div>
</div>
```

### 6.3 Botones
```css
.btn { padding: 10px 16px; border-radius: 8px; border: none;
  font-weight: 600; cursor: pointer; transition: opacity .15s, transform .15s; }
.btn-primary { background: var(--acc); color: #fff; }
.btn-primary:hover { opacity: .92; }
.btn-primary:active { transform: scale(.98); }
.btn-ghost { background: transparent; color: var(--fg); border: 1px solid var(--border); }
.btn-danger { background: var(--err); color: #fff; }
```

### 6.4 Inputs
```css
.input { width: 100%; padding: 10px 12px; border: 1px solid var(--border);
  border-radius: 8px; background: var(--bg); color: var(--fg); font-size: .95rem; }
.input:focus { outline: none; border-color: var(--acc);
  box-shadow: 0 0 0 3px var(--acc-soft); }
```

### 6.5 Toggle / Switch
```css
.toggle { position: relative; width: 48px; height: 28px; }
.toggle input { opacity: 0; width: 0; height: 0; }
.toggle-slider { position: absolute; inset: 0; background: var(--border);
  border-radius: 14px; transition: .2s; }
.toggle-slider::before { content: ""; position: absolute; width: 22px; height: 22px;
  left: 3px; bottom: 3px; background: #fff; border-radius: 50%; transition: .2s; }
.toggle input:checked + .toggle-slider { background: var(--acc); }
.toggle input:checked + .toggle-slider::before { transform: translateX(20px); }
```

---

## 7. Animaciones y Motion

```css
@media (prefers-reduced-motion: reduce) {
  *, *::before, *::after { animation-duration: 0.01ms !important; }
}
.transition { transition: background .2s, color .2s, border-color .15s, box-shadow .15s, transform .15s; }
```

---

## 8. Accesibilidad (WCAG AA)

- **Contraste:** `--fg` sobre `--bg` = 15.8:1 (AAA); `--fg-muted` = 7.2:1 (AA)
- **Focus visible:** `:focus-visible { outline: 2px solid var(--acc); outline-offset: 2px; }`
- **ARIA:** `role="region" aria-label="..."` en secciones; `aria-live="polite"` en valores live
- **Tamaño touch:** Mínimo 44×44px en botones/inputs móviles

---

## 9. Internacionalización (i18n)

```js
const I18N = {
  es: { dashboard: 'Dashboard', sensors: 'Sensores', ... },
  en: { dashboard: 'Dashboard', sensors: 'Sensors', ... }
};
function applyLang(l) { document.querySelectorAll('[data-i18n]').forEach(el => {
  const k = el.getAttribute('data-i18n');
  if (I18N[l]?.[k]) el.textContent = I18N[l][k];
}); }
```

---

## 10. Assets en PROGMEM (ESP32)

```cpp
// HTML minificado + gzip en PROGMEM
static const char kIndexHtml[] PROGMEM = R"html(...)html";
// Servir con Content-Encoding: gzip
```

**Regla:** Zero heap para assets estáticos. Dashboard completo < 80 KB gzipped.

---

## 11. Uso en Proyectos Derivados

```bash
# Copiar a tu proyecto
cp ESP32-Base/docs/DESIGN_SYSTEM_BASE.md docs/DESIGN_SYSTEM.md
# Adaptar colores de acento si cambia la marca
# --acc: #06b6d4 (teal Base) → tu color de marca
```

---

**FIN — Este archivo es la base visual. Copiar y referenciar, no reescribir.**