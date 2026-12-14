#pragma once

#include <cstdint>

#include "core/ConfigManager.hpp"

// =============================================================================
// ESP32-Base — Gestor del MCP23S17 (expansor GPIO por SPI, 16 pines)
// =============================================================================
// Mismo rol que GpioManager (entradas/salidas digitales) pero por bus SPI en
// lugar de I²C. El bus SPI debe estar ya inicializado (SemaCore lo hace una
// única vez cuando hay algún dispositivo SPI).

namespace base {

class Mcp23s17Manager {
public:
  void apply(const Mcp23s17Config& cfg);
  void pinMode(uint8_t pin, uint8_t mode);
  void digitalWrite(uint8_t pin, uint8_t value);
  int digitalRead(uint8_t pin) const;
  
  // NUEVO: Interrupciones
  void enableInterrupts(uint8_t port, uint16_t mask, uint8_t mode);  // mode: CHANGE/FALLING/RISING
  void disableInterrupts(uint8_t port);
  uint16_t getInterruptFlags(uint8_t port);  // Qué pines dispararon
  void clearInterrupts(uint8_t port);
  
  // NUEVO: Multi-chip
  void selectChip(uint8_t chipIndex);  // Seleccionar chip por índice (0-7)
  
  const Mcp23s17Config& config() const { return cfg_; }
  bool ready() const { return ready_; }

private:
  Mcp23s17Config cfg_;
  bool ready_ = false;
  uint8_t currentChip_ = 0;  // Chip seleccionado actualmente (0-7)
};

}  // namespace base
