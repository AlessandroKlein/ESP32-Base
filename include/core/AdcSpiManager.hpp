#pragma once

#include <cstdint>

#include "core/ConfigManager.hpp"

// =============================================================================
// ESP32-Base — Gestor de ADC SPI (MCP3008 / MCP3208)
// =============================================================================
// ADC de 8 canales por SPI. MCP3008 = 10-bit, MCP3208 = 12-bit.

namespace base {

class AdcSpiManager {
public:
  void apply(const AdcSpiConfig& cfg);
  int16_t readChannel(uint8_t channel);  // Raw ADC value
  float readVoltage(uint8_t channel);    // Voltaje en V
  
  const AdcSpiConfig& config() const { return cfg_; }
  bool ready() const { return ready_; }

private:
  AdcSpiConfig cfg_;
  bool ready_ = false;
  
  // Helpers
  int16_t readMcp3008(uint8_t channel);
  int16_t readMcp3208(uint8_t channel);
};

}  // namespace base