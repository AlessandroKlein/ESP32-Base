#pragma once

#include <cstdint>
#include <functional>
#include <vector>
#include <Arduino.h>

// =============================================================================
// ESP32-Base — Gestión de energía extendida
// =============================================================================
// D-0021 / D-0054. Perfiles energéticos, deep sleep, ULP coprocessor,
// control WiFi/BT, wake sources múltiples, medición de energía.

namespace base {

enum class EnergyProfile : uint8_t {
  Performance,
  Normal,
  LowPower,
  UltraLowPower
};

inline const char* energyProfileName(EnergyProfile p) {
  switch (p) {
    case EnergyProfile::Performance: return "performance";
    case EnergyProfile::Normal: return "normal";
    case EnergyProfile::LowPower: return "low_power";
    case EnergyProfile::UltraLowPower: return "ultra_low_power";
    default: return "unknown";
  }
}

// Fuentes de wake-up para deep sleep
enum class WakeupSource : uint8_t {
  Timer = 0,        // Timer RTC
  GPIO = 1,         // EXT0/EXT1 (GPIO RTC)
  ULP = 2,          // ULP coprocessor
  WiFi = 3,         // WiFi (light sleep only)
  BT = 4,           // Bluetooth (light sleep only)
  Touch = 5,        // Touch sensor
  None = 255
};

// Configuración de perfil energético (extendida, evita conflicto con ConfigManager::EnergyConfig)
struct PowerEnergyConfig {
  EnergyProfile profile = EnergyProfile::Normal;
  uint32_t sleepDurationSec = 300;        // duracion deep sleep por defecto
  bool wifiOffDuringSleep = true;         // apagar WiFi en deep sleep
  bool btOffDuringSleep = true;           // apagar BT en deep sleep
  uint8_t ulpWakeupPin = 255;             // pin para wake ULP (255 = deshabilitado)
  uint16_t ulpCheckIntervalMs = 1000;     // intervalo chequeo ULP
  bool autoLightSleep = false;            // light sleep automático entre tareas
  uint32_t lightSleepMinMs = 100;         // min ms para light sleep
};

class PowerManager {
public:
  static PowerManager& instance();

  EnergyProfile profile() const { return profile_; }
  void setProfile(EnergyProfile p);
  
  const PowerEnergyConfig& config() const { return config_; }
  void setConfig(const PowerEnergyConfig& cfg);

  // Deep sleep con wake sources configurables
  void sleep(uint64_t seconds = 0);                    // 0 = usa config.sleepDurationSec
  void sleep(const std::vector<WakeupSource>& sources, uint64_t seconds = 0);
  
  // Wake sources individuales
  void enableTimerWakeup(uint64_t seconds);
  void enableGpioWakeup(uint8_t pin, bool highLevel = true);  // EXT0
  void enableGpioWakeupMask(uint64_t mask, bool highLevel = true); // EXT1
  void enableULPWakeup(uint8_t pin = 255);           // ULP coprocessor
  void enableTouchWakeup(uint16_t threshold = 400);   // Touch pad
  void enableWifiWakeup();                           // Light sleep + WiFi
  void enableRainWakeup(uint8_t pin);                 // Wake from rain gauge (GPIO/EXT0)
  void disableAllWakeups();
  
  // ULP Coprocessor
  bool ulpLoadProgram(const uint8_t* program, size_t size, uint32_t loadAddr = 0);
  bool ulpStart(uint32_t entryPoint = 0);
  void ulpStop();
  void ulpSetWakeupInterval(uint32_t periodUs);
  int32_t ulpGetData(uint32_t offset) const;
  void ulpSetData(uint32_t offset, int32_t value);
  
  // Control WiFi/BT para ahorro energético
  void wifiPowerSave(bool enable);                    // Modem sleep / light sleep
  void wifiOff();                                     // Apagar WiFi radio
  void wifiOn();                                      // Encender WiFi radio
  void btOff();                                       // Apagar Bluetooth
  void btOn();                                        // Encender Bluetooth
  bool isWifiOn() const;
  bool isBtOn() const;
  
  // Wake reason y diagnóstico
  uint32_t wakeReason() const;                        // esp_sleep_get_wakeup_cause()
  String wakeReasonName() const;
  uint64_t sleepTimeUs() const;                       // tiempo real dormido (RTC)
  
  // Medición de energía (requiere hardware: INA219, ADC, etc.)
  float getBatteryVoltage() const;                    // V
  float getBatteryCurrent() const;                    // mA
  float getBatteryPower() const;                      // mW
  float getBatteryPercentage() const;                 // 0-100%
  bool isCharging() const;
  
  // Callback al despertar
  void setWakeupCallback(std::function<void()> cb) { wakeupCallback_ = std::move(cb); }

private:
  PowerManager() = default;
  
  EnergyProfile profile_ = EnergyProfile::Normal;
  PowerEnergyConfig config_;
  std::function<void()> wakeupCallback_;
  
  void applyProfile();
  void prepareSleep(const std::vector<WakeupSource>& sources, uint64_t seconds);
  void restoreAfterWake();
};

}  // namespace base