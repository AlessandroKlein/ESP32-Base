#pragma once

#include <cstdint>

#include "core/ConfigManager.hpp"

// =============================================================================
// ESP32-Base — Gestor de shift registers (74HC595 salida / 74HC165 entrada)
// =============================================================================
// Expansión digital bit-banged de 8 bits por 3 pines (data, clock, latch).

namespace base {

class ShiftRegisterManager {
public:
  void apply(const std::vector<ShiftRegisterConfig>& cfg);
  void writeByte(uint8_t value);   // escribe en todos los 74HC595
  uint8_t readByte();              // lee del primer 74HC165
  
  // NUEVO: Cascada de 74HC165
  uint16_t readWord();             // 16 bits (2 chips 74HC165 en cascada)
  uint32_t readDword();            // 32 bits (4 chips)
  std::vector<uint8_t> readCascade();  // Vector con bytes de cada chip

  bool configured() const { return !cfg_.empty(); }
  bool hasOutput() const;
  bool hasInput() const;

private:
  std::vector<ShiftRegisterConfig> cfg_;
};

}  // namespace base
