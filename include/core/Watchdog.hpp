#pragma once

#include <cstdint>

// =============================================================================
// ESP32-Base — Watchdog jerárquico (D-0019) + RTC Watchdog (RWDT)
// =============================================================================
// Task watchdog del ESP32 (TWDT) para el bucle principal: reinicia el SoC si el loop
// se bloquea más del timeout configurado.
// RTC watchdog (RWDT) para protección a nivel de hardware (independiente del core).
// Ambos pueden coexistir: TWDT para tareas FreeRTOS, RWDT para fallos de hardware.

namespace base {

enum class WatchdogType : uint8_t {
  TWDT,       // Task Watchdog Timer (FreeRTOS)
  RWDT,       // RTC Watchdog Timer (hardware)
  BOTH        // Ambos
};

class Watchdog {
public:
  // Inicializa TWDT (tareas FreeRTOS) y opcionalmente RWDT (hardware)
  bool begin(uint32_t timeoutSeconds = 10, WatchdogType type = WatchdogType::TWDT);
  
  // Feed del TWDT (llamar en loop principal)
  void feed();
  
  // Feed del RWDT (si está habilitado)
  void feedRwdt();
  
  // Habilitar/deshabilitar RWDT en runtime
  void enableRwdt(bool enable);
  bool isRwdtEnabled() const { return rwdtEnabled_; }
  
  WatchdogType type() const { return type_; }

private:
  bool started_ = false;
  bool rwdtEnabled_ = false;
  WatchdogType type_ = WatchdogType::TWDT;
  
  // Configuración RWDT
  void initRwdt(uint32_t timeoutSeconds);
};

}  // namespace base
