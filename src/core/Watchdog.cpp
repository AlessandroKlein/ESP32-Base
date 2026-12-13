#include "core/Watchdog.hpp"

#include "esp_task_wdt.h"
#include "esp_sleep.h"
#if !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
#include "soc/rtc_cntl_reg.h"
#endif

namespace base {

bool Watchdog::begin(uint32_t timeoutSeconds, WatchdogType type) {
  type_ = type;
  
  // Inicializar TWDT (Task Watchdog Timer)
  const esp_task_wdt_config_t cfg = {
      .timeout_ms = timeoutSeconds * 1000,
      .idle_core_mask = (1 << 0) | (1 << 1),  // supervisar ambos cores
      .trigger_panic = true,
  };
  esp_err_t err = esp_task_wdt_init(&cfg);
  if (err == ESP_ERR_INVALID_STATE) {
    // El core de Arduino ya inicializó el TWDT (default 5 s): reconfigurar
    esp_task_wdt_reconfigure(&cfg);
  } else if (err != ESP_OK) {
    return false;
  }
  started_ = (esp_task_wdt_add(NULL) == ESP_OK);
  
  // Inicializar RWDT si se solicita
  if (type == WatchdogType::RWDT || type == WatchdogType::BOTH) {
    initRwdt(timeoutSeconds);
  }
  
  return started_;
}

void Watchdog::initRwdt(uint32_t timeoutSeconds) {
#if !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
  // RWDT usa reloj RTC (lento ~32kHz o rápido 8MHz)
  // Timeout en ciclos de reloj RTC: timeoutSeconds * RTC_CLK_FREQ
  // Para reloj lento (~32.768 kHz): ciclos = timeoutSeconds * 32768
  uint32_t cycles = timeoutSeconds * 32768;
  
  // Configurar RWDT etapa 0: reiniciar sistema
  REG_WRITE(RTC_CNTL_WDTCONFIG0_REG, 0);  // Limpiar config
  REG_WRITE(RTC_CNTL_WDTCONFIG1_REG, cycles);
  REG_WRITE(RTC_CNTL_WDTCONFIG2_REG, 0);
  REG_WRITE(RTC_CNTL_WDTCONFIG3_REG, 0);
  REG_WRITE(RTC_CNTL_WDTCONFIG4_REG, 0);
  
  // Habilitar RWDT: etapa 0 = system reset, acción = reset
  REG_SET_BIT(RTC_CNTL_WDTCONFIG0_REG, RTC_CNTL_WDT_EN);
#if defined(RWDT_LL_STG_SEL_RESET_SYSTEM)
  REG_SET_FIELD(RTC_CNTL_WDTCONFIG0_REG, RTC_CNTL_WDT_STG0, RWDT_LL_STG_SEL_RESET_SYSTEM);
#elif defined(RTC_WDT_STG_SEL_RESET_SYSTEM)
  REG_SET_FIELD(RTC_CNTL_WDTCONFIG0_REG, RTC_CNTL_WDT_STG0, RTC_WDT_STG_SEL_RESET_SYSTEM);
#else
  REG_SET_FIELD(RTC_CNTL_WDTCONFIG0_REG, RTC_CNTL_WDT_STG0, 3);  // reset system
#endif
  
  // Desbloquear escritura en RWDT
  REG_WRITE(RTC_CNTL_WDTWPROTECT_REG, RTC_CNTL_WDT_WKEY_V);
  
  rwdtEnabled_ = true;
#else
  (void)timeoutSeconds;
  // C6/C61 no tienen RWDT en los mismos registros; usar solo TWDT
  rwdtEnabled_ = false;
#endif
}

void Watchdog::feed() {
  if (started_) {
    esp_task_wdt_reset();
  }
  if (rwdtEnabled_) {
    feedRwdt();
  }
}

void Watchdog::feedRwdt() {
  if (rwdtEnabled_) {
#if !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
    // Reiniciar contador RWDT (alimentar al perro)
    REG_WRITE(RTC_CNTL_WDTFEED_REG, 1);
#endif
  }
}

void Watchdog::enableRwdt(bool enable) {
#if !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32C61)
  if (enable && !rwdtEnabled_) {
    // Inicializar con timeout por defecto si no estaba inicializado
    initRwdt(10);
  } else if (!enable && rwdtEnabled_) {
    // Deshabilitar RWDT
    REG_WRITE(RTC_CNTL_WDTWPROTECT_REG, RTC_CNTL_WDT_WKEY_V);
    REG_CLR_BIT(RTC_CNTL_WDTCONFIG0_REG, RTC_CNTL_WDT_EN);
    rwdtEnabled_ = false;
  }
#else
  (void)enable;
#endif
}

}  // namespace base