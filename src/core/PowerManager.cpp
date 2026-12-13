#include "core/PowerManager.hpp"

#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_sleep.h"
#include "esp_wifi.h"
#include "base/chip.hpp"
#if BASE_HAVE_BT_CLASSIC
#include "esp_bt.h"
#include "esp_bt_main.h"
#endif
#include "esp_timer.h"
#if !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
#include "ulp.h"
#if SOC_ULP_HAS_RISCV
#include "ulp_riscv.h"
#endif
#include "soc/rtc_cntl_reg.h"
#include "soc/soc_ulp.h"
#endif
#include <Arduino.h>
#if SOC_TOUCH_SENSOR_SUPPORTED
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include "driver/touch_pad.h"
#pragma GCC diagnostic pop
#endif

namespace base {

PowerManager& PowerManager::instance() {
  static PowerManager mgr;
  return mgr;
}

void PowerManager::applyProfile() {
  switch (profile_) {
    case EnergyProfile::Performance:
      // CPU max freq, WiFi/BT on, no sleep
      config_.wifiOffDuringSleep = false;
      config_.btOffDuringSleep = false;
      config_.autoLightSleep = false;
      break;
    case EnergyProfile::Normal:
      config_.wifiOffDuringSleep = true;
      config_.btOffDuringSleep = true;
      config_.autoLightSleep = true;
      config_.lightSleepMinMs = 100;
      break;
    case EnergyProfile::LowPower:
      config_.wifiOffDuringSleep = true;
      config_.btOffDuringSleep = true;
      config_.autoLightSleep = true;
      config_.lightSleepMinMs = 500;
      config_.sleepDurationSec = 600;
      break;
    case EnergyProfile::UltraLowPower:
      config_.wifiOffDuringSleep = true;
      config_.btOffDuringSleep = true;
      config_.autoLightSleep = true;
      config_.lightSleepMinMs = 1000;
      config_.sleepDurationSec = 3600;
      config_.ulpWakeupPin = 255;  // solo ULP wake
      break;
  }
}

void PowerManager::setProfile(EnergyProfile p) {
  profile_ = p;
  applyProfile();
}

void PowerManager::setConfig(const PowerEnergyConfig& cfg) {
  config_ = cfg;
}

// =============================================================================
// Deep Sleep con wake sources configurables
// =============================================================================
void PowerManager::sleep(uint64_t seconds) {
  if (seconds == 0) seconds = config_.sleepDurationSec;
  sleep({}, seconds);
}

void PowerManager::sleep(const std::vector<WakeupSource>& sources, uint64_t seconds) {
  if (seconds == 0) seconds = config_.sleepDurationSec;
  
  prepareSleep(sources, seconds);
  
  if (wakeupCallback_) {
    wakeupCallback_();
  }
  
  esp_deep_sleep_start();
}

void PowerManager::prepareSleep(const std::vector<WakeupSource>& sources, uint64_t seconds) {
  // Deshabilitar todos los wakeups previos
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  
  // Timer RTC (siempre habilitado como fallback)
  if (seconds > 0) {
    enableTimerWakeup(seconds);
  }
  
  // Wake sources adicionales
  for (WakeupSource src : sources) {
    switch (src) {
      case WakeupSource::GPIO:
        // Se configura via enableGpioWakeup() antes
        break;
      case WakeupSource::ULP:
        if (config_.ulpWakeupPin != 255) {
          enableULPWakeup(config_.ulpWakeupPin);
        }
        break;
      case WakeupSource::Touch:
        // Se configura via enableTouchWakeup()
        break;
      case WakeupSource::WiFi:
        enableWifiWakeup();
        break;
      case WakeupSource::BT:
        // BT wake solo en light sleep
        break;
      default:
        break;
    }
  }
  
  // Configurar WiFi/BT para sleep
  if (config_.wifiOffDuringSleep) {
    wifiOff();
  }
  if (config_.btOffDuringSleep) {
    btOff();
  }
}

void PowerManager::restoreAfterWake() {
  if (config_.wifiOffDuringSleep) {
    wifiOn();
  }
  if (config_.btOffDuringSleep) {
    btOn();
  }
}

// =============================================================================
// Wake sources individuales
// =============================================================================
void PowerManager::enableTimerWakeup(uint64_t seconds) {
  esp_sleep_enable_timer_wakeup(seconds * 1000000ULL);
}

void PowerManager::enableGpioWakeup(uint8_t pin, bool highLevel) {
  #if SOC_PM_SUPPORT_EXT0_WAKEUP
  esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(pin), highLevel ? 1 : 0);
  #elif defined(CONFIG_IDF_TARGET_ESP32C3) || defined(CONFIG_IDF_TARGET_ESP32C6) || defined(CONFIG_IDF_TARGET_ESP32C61)
  // C3/C6 uses new API
  esp_sleep_enable_gpio_wakeup();
  // Note: C3/C6 uses GPIO wakeup on HP periph powerdown; exact pin config varies
  #else
  esp_deep_sleep_enable_gpio_wakeup(1ULL << pin, highLevel ? ESP_GPIO_WAKEUP_GPIO_HIGH : ESP_GPIO_WAKEUP_GPIO_LOW);
  #endif
}

void PowerManager::enableGpioWakeupMask(uint64_t mask, bool highLevel) {
  #if SOC_PM_SUPPORT_EXT1_WAKEUP
  #if defined(ESP_EXT1_WAKEUP_ANY_LOW)
  esp_sleep_enable_ext1_wakeup(mask, highLevel ? ESP_EXT1_WAKEUP_ANY_HIGH : ESP_EXT1_WAKEUP_ANY_LOW);
  #else
  esp_sleep_enable_ext1_wakeup(mask, highLevel ? ESP_EXT1_WAKEUP_ANY_HIGH : ESP_EXT1_WAKEUP_ALL_LOW);
  #endif
  #endif
}

void PowerManager::enableULPWakeup(uint8_t pin) {
#if !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
  if (pin != 255) {
    config_.ulpWakeupPin = pin;
    // Configurar pin como RTC GPIO para ULP
    rtc_gpio_init(static_cast<gpio_num_t>(pin));
    rtc_gpio_set_direction(static_cast<gpio_num_t>(pin), RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_en(static_cast<gpio_num_t>(pin));
  }
  // ULP wake se habilita al iniciar ULP con ulpStart()
#else
  (void)pin;
#endif
}

void PowerManager::enableTouchWakeup(uint16_t threshold) {
  #if SOC_TOUCH_SENSOR_SUPPORTED
  // Touch sensor APIs deprecated; using legacy for now
  touch_pad_init();
  touch_pad_set_thresh(TOUCH_PAD_NUM0, threshold);  // GPIO4 = TOUCH_PAD_NUM0
  #if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C6
  // New API: single argument
  touch_pad_config(TOUCH_PAD_NUM0);
  #else
  // Legacy API: two arguments
  touch_pad_config(TOUCH_PAD_NUM0, threshold);
  #endif
  esp_sleep_enable_touchpad_wakeup();
  #endif
}

void PowerManager::enableWifiWakeup() {
  // Solo para light sleep: WiFi mantiene conexión
  esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
  // Nota: deep sleep apaga WiFi; para mantener WiFi usar light sleep
}

void PowerManager::enableRainWakeup(uint8_t pin) {
  // Wake desde pluviómetro (GPIO RTC) - usa EXT0
  if (pin != 0 && pin != 255) {
    enableGpioWakeup(pin, true);  // Flanco ascendente (pulso del cangilón)
  }
}

void PowerManager::disableAllWakeups() {
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
}

// =============================================================================
// ULP Coprocessor (RISC-V en ESP32-S2/S3/C3, FSM en ESP32 clásico)
// =============================================================================
bool PowerManager::ulpLoadProgram(const uint8_t* program, size_t size, uint32_t loadAddr) {
#if !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
  // Para ULP RISC-V (ESP32-S2/S3/C3/C6)
  #if CONFIG_ULP_COPROC_TYPE_RISCV
  ulp_riscv_cfg_t cfg = {
    .wakeup_source = ULP_RISCV_WAKEUP_SOURCE_ANY,
    .ulp_halt = false,
  };
  esp_err_t err = ulp_riscv_load_binary(program, size, &cfg);
  return err == ESP_OK;
  #else
  // ULP FSM (ESP32 clásico)
  esp_err_t err = ulp_load_binary(loadAddr, program, size);
  return err == ESP_OK;
  #endif
#else
  (void)program;
  (void)size;
  (void)loadAddr;
  return false;
#endif
}

bool PowerManager::ulpStart(uint32_t entryPoint) {
#if !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
  #if CONFIG_ULP_COPROC_TYPE_RISCV
  esp_err_t err = ulp_riscv_run();
  if (err == ESP_OK && config_.ulpWakeupPin != 255) {
    // Habilitar wake por ULP
    esp_sleep_enable_ulp_wakeup();
  }
  return err == ESP_OK;
  #else
  esp_err_t err = ulp_run(entryPoint);
  if (err == ESP_OK && config_.ulpWakeupPin != 255) {
    esp_sleep_enable_ulp_wakeup();
  }
  return err == ESP_OK;
  #endif
#else
  (void)entryPoint;
  return false;
#endif
}

void PowerManager::ulpStop() {
#if !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
  #if CONFIG_ULP_COPROC_TYPE_RISCV
  ulp_riscv_halt();
  #else
  // ULP FSM: use ulp_run with 0 to stop
  ulp_run(0);
  #endif
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ULP);
#else
  // No-op for C3/C6
#endif
}

void PowerManager::ulpSetWakeupInterval(uint32_t periodUs) {
#if !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
  #if CONFIG_ULP_COPROC_TYPE_RISCV
  ulp_riscv_timer_en(periodUs);
  #else
  ulp_set_wakeup_period(0, periodUs);
  #endif
#else
  (void)periodUs;
#endif
}

int32_t PowerManager::ulpGetData(uint32_t offset) const {
#if !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
  #if CONFIG_ULP_COPROC_TYPE_RISCV
  return RTC_SLOW_MEM[offset];
  #else
  return RTC_SLOW_MEM[offset];
  #endif
#else
  (void)offset;
  return 0;
#endif
}

void PowerManager::ulpSetData(uint32_t offset, int32_t value) {
#if !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
  #if CONFIG_ULP_COPROC_TYPE_RISCV
  RTC_SLOW_MEM[offset] = value;
  #else
  RTC_SLOW_MEM[offset] = value;
  #endif
#else
  (void)offset;
  (void)value;
#endif
}

// =============================================================================
// Control WiFi/BT
// =============================================================================
void PowerManager::wifiPowerSave(bool enable) {
  if (enable) {
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
  } else {
    esp_wifi_set_ps(WIFI_PS_NONE);
  }
}

void PowerManager::wifiOff() {
  esp_wifi_stop();
  esp_wifi_deinit();
}

void PowerManager::wifiOn() {
  // Requiere reinicializar WiFi desde WiFiManager
  // Se llama desde SemaCore después de wake
}

bool PowerManager::isWifiOn() const {
  wifi_mode_t mode;
  esp_wifi_get_mode(&mode);
  return mode != WIFI_MODE_NULL;
}

void PowerManager::btOff() {
  #if BASE_HAVE_BT_CLASSIC
  esp_bt_controller_disable();
  esp_bt_controller_deinit();
  #endif
}

void PowerManager::btOn() {
  #if BASE_HAVE_BT_CLASSIC
  // Requiere reinicializar BT
  #endif
}

bool PowerManager::isBtOn() const {
  #if BASE_HAVE_BT_CLASSIC
  return esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_ENABLED;
  #else
  return false;
  #endif
}

// =============================================================================
// Wake reason y diagnóstico
// =============================================================================
uint32_t PowerManager::wakeReason() const {
  return static_cast<uint32_t>(esp_sleep_get_wakeup_cause());
}

String PowerManager::wakeReasonName() const {
  uint32_t reason = wakeReason();
  switch (reason) {
    case ESP_SLEEP_WAKEUP_TIMER: return "Timer RTC";
    case ESP_SLEEP_WAKEUP_EXT0: return "GPIO EXT0";
    case ESP_SLEEP_WAKEUP_EXT1: return "GPIO EXT1";
    case ESP_SLEEP_WAKEUP_TOUCHPAD: return "Touch";
    case ESP_SLEEP_WAKEUP_ULP: return "ULP Coprocessor";
    case ESP_SLEEP_WAKEUP_GPIO: return "GPIO (light sleep)";
    case ESP_SLEEP_WAKEUP_UART: return "UART";
    case ESP_SLEEP_WAKEUP_WIFI: return "WiFi";
#if BASE_HAVE_BT_CLASSIC
    case ESP_SLEEP_WAKEUP_BT: return "Bluetooth";
#endif
    case ESP_SLEEP_WAKEUP_ALL: return "Cualquiera";
    default: return "Desconocido (" + String(reason) + ")";
  }
}

uint64_t PowerManager::sleepTimeUs() const {
  // Tiempo dormido desde el último boot (aproximado)
  return esp_timer_get_time();
}

// =============================================================================
// Medición de energía (requiere hardware externo: INA219, ADC, etc.)
// =============================================================================
float PowerManager::getBatteryVoltage() const {
  // Placeholder: implementar según hardware (ADC, INA219, etc.)
  // Ejemplo con ADC interno en GPIO34 (divisor 11:1 para 12V):
  // return analogRead(34) * (3.3 / 4095.0) * 11.0;
  return 0.0f;
}

float PowerManager::getBatteryCurrent() const {
  // Placeholder: INA219 en I2C, shunt resistor
  return 0.0f;
}

float PowerManager::getBatteryPower() const {
  return getBatteryVoltage() * getBatteryCurrent();
}

float PowerManager::getBatteryPercentage() const {
  float v = getBatteryVoltage();
  if (v <= 0) return 0.0f;
  // Li-ion 3.7V nominal: 3.0V = 0%, 4.2V = 100%
  float pct = (v - 3.0f) / (4.2f - 3.0f) * 100.0f;
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  return pct;
}

bool PowerManager::isCharging() const {
  // Placeholder: leer pin de carga (TP4056 STAT pin, etc.)
  return false;
}

}  // namespace base