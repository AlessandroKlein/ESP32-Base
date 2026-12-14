#include "core/Mcp23s17Manager.hpp"

#include "base/board_config.h"

#if BASE_USE_MCP23S17
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_MCP23X17.h>

namespace base {

// Array de chips para multi-chip (máx 8 chips con direcciones SPI 0x00-0x07)
static Adafruit_MCP23X17 g_mcp[8];
static uint8_t g_chipCount = 1;
static uint8_t g_currentChip = 0;

void Mcp23s17Manager::apply(const Mcp23s17Config& cfg) {
  cfg_ = cfg;
  ready_ = false;
  currentChip_ = 0;
  
  if (cfg_.csPin == 0) {
    return;  // sin chip conectado
  }
  
  // Determinar número de chips
  g_chipCount = cfg_.chipCount > 0 ? cfg_.chipCount : 1;
  if (g_chipCount > 8) g_chipCount = 8;
  
  // Inicializar cada chip con su dirección SPI
  bool anyReady = false;
  for (uint8_t i = 0; i < g_chipCount; ++i) {
    uint8_t addr = (cfg_.spiAddresses[i] > 0) ? (cfg_.spiAddresses[i] - 1) : 0;  // 1-8 -> 0x00-0x07
    if (addr > 7) addr = 0;
    
    if (g_mcp[i].begin_SPI(cfg_.csPin, &SPI, addr)) {
      anyReady = true;
      
      // Configurar pines para este chip
      for (uint8_t pin = 0; pin < 16; ++pin) {
        if (cfg_.pinModes[pin] == 0) continue;
        uint8_t mode = (cfg_.pinModes[pin] == 1) ? OUTPUT : INPUT;
        g_mcp[i].pinMode(pin, mode);
        if (mode == OUTPUT) {
          g_mcp[i].digitalWrite(pin, LOW);
        }
      }
      
      // Configurar interrupciones si habilitadas
#if BASE_USE_MCP23S17_IRQ
      if (cfg_.intAPin != 0 || cfg_.intBPin != 0) {
        // Configurar pines de interrupción del ESP32
        if (cfg_.intAPin != 0) pinMode(cfg_.intAPin, INPUT_PULLUP);
        if (cfg_.intBPin != 0 && cfg_.intBPin != cfg_.intAPin) pinMode(cfg_.intBPin, INPUT_PULLUP);
        
        // Configurar registros de interrupción del MCP23S17
        // IOCON: MIRROR (bit 6), INTPOL (bit 1), ODR (bit 2)
        uint8_t iocon = 0;
        if (cfg_.intMirror) iocon |= (1 << 6);  // MIRROR
        if (!cfg_.intActiveLow) iocon |= (1 << 1);  // INTPOL = 1 = activo HIGH
        if (cfg_.intOpenDrain) iocon |= (1 << 2);  // ODR = 1 = open-drain
        g_mcp[i].writeRegister(0x0A, iocon);  // IOCON.A
        g_mcp[i].writeRegister(0x0B, iocon);  // IOCON.B
      }
#endif
    }
  }
  
  ready_ = anyReady;
}

void Mcp23s17Manager::selectChip(uint8_t chipIndex) {
  if (chipIndex < g_chipCount) {
    currentChip_ = chipIndex;
  }
}

void Mcp23s17Manager::pinMode(uint8_t pin, uint8_t mode) {
  if (ready_ && pin < 16) {
    g_mcp[currentChip_].pinMode(pin, mode);
  }
}

void Mcp23s17Manager::digitalWrite(uint8_t pin, uint8_t value) {
  if (ready_ && pin < 16) {
    g_mcp[currentChip_].digitalWrite(pin, value ? HIGH : LOW);
  }
}

int Mcp23s17Manager::digitalRead(uint8_t pin) const {
  if (ready_ && pin < 16) {
    return g_mcp[currentChip_].digitalRead(pin);
  }
  return 0;
}

// ===== Interrupciones =====

void Mcp23s17Manager::enableInterrupts(uint8_t port, uint16_t mask, uint8_t mode) {
#if BASE_USE_MCP23S17_IRQ
  if (!ready_) return;
  if (port > 1) return;  // 0 = Puerto A (pines 0-7), 1 = Puerto B (pines 8-15)
  
  // GPINTEN: habilitar interrupción en pines con máscara
  uint8_t reg = (port == 0) ? 0x04 : 0x05;  // GPINTEN.A / GPINTEN.B
  g_mcp[currentChip_].writeRegister(reg, mask & 0xFF);
  g_mcp[currentChip_].writeRegister(reg + 0x10, (mask >> 8) & 0xFF);
  
  // DEFVAL: valor por defecto para comparación (opcional)
  // INTCON: control de interrupción (0 = change, 1 = comparar con DEFVAL)
  uint8_t intcon = (mode == CHANGE) ? 0x00 : 0xFF;
  reg = (port == 0) ? 0x08 : 0x09;  // INTCON.A / INTCON.B
  g_mcp[currentChip_].writeRegister(reg, intcon);
  g_mcp[currentChip_].writeRegister(reg + 0x10, intcon);
  
  // Limpiar interrupciones pendientes
  clearInterrupts(port);
#endif
}

void Mcp23s17Manager::disableInterrupts(uint8_t port) {
#if BASE_USE_MCP23S17_IRQ
  if (!ready_) return;
  if (port > 1) return;
  
  uint8_t reg = (port == 0) ? 0x04 : 0x05;  // GPINTEN.A / GPINTEN.B
  g_mcp[currentChip_].writeRegister(reg, 0x00);
  g_mcp[currentChip_].writeRegister(reg + 0x10, 0x00);
#endif
}

uint16_t Mcp23s17Manager::getInterruptFlags(uint8_t port) {
#if BASE_USE_MCP23S17_IRQ
  if (!ready_) return 0;
  if (port > 1) return 0;
  
  // INTF: flags de interrupción
  uint8_t reg = (port == 0) ? 0x0E : 0x0F;  // INTF.A / INTF.B
  uint8_t low = g_mcp[currentChip_].readRegister(reg);
  uint8_t high = g_mcp[currentChip_].readRegister(reg + 0x10);
  return (static_cast<uint16_t>(high) << 8) | low;
#else
  return 0;
#endif
}

void Mcp23s17Manager::clearInterrupts(uint8_t port) {
#if BASE_USE_MCP23S17_IRQ
  if (!ready_) return;
  if (port > 1) return;
  
  // Leer INTCAP limpia la interrupción
  uint8_t reg = (port == 0) ? 0x10 : 0x11;  // INTCAP.A / INTCAP.B
  (void)g_mcp[currentChip_].readRegister(reg);
  (void)g_mcp[currentChip_].readRegister(reg + 0x10);
#endif
}

}  // namespace base
#endif  // BASE_USE_MCP23S17