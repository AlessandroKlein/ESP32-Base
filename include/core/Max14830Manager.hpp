#pragma once

#include <cstdint>

#include "core/ConfigManager.hpp"

// =============================================================================
// ESP32-Base — Gestor del MAX14830 (quad UART por SPI, 4 puertos)
// =============================================================================
// Expone 4 UARTs independientes a través del bus SPI. Útil para conectar
// periféricos serie (Modbus RTU, Zigbee, LoRa, GPS, sensores serie) cuando
// los UART nativos del ESP32 son insuficientes. Cada puerto tiene su propio
// FIFO de 64 bytes y soporta hasta 16 Mbps.
//
// NOTA: No existe librería Arduino oficial. Implementación mínima basada en
// datasheet MAX14830. Requiere SPI ya inicializado (SemaCore lo hace).

namespace base {

class Max14830Manager {
public:
  struct Config {
    uint8_t csPin = 0;       // chip select SPI (0 = no usar)
    uint32_t baudrate = 9600; // baudios por defecto
    uint8_t portModes[4] = {0}; // 0=no usado, 1=usado
  };

  void apply(const Config& cfg);
  size_t write(uint8_t port, const uint8_t* buf, size_t len);
  int available(uint8_t port);
  int read(uint8_t port);
  bool setBaudrate(uint8_t port, uint32_t baud);

  const Config& config() const { return cfg_; }
  bool ready() const { return ready_; }

private:
  Config cfg_;
  bool ready_ = false;
  
  // Registros MAX14830 (datasheet)
  enum Reg : uint8_t {
    R_MODE1 = 0x00,
    R_MODE2 = 0x01,
    R_LCR = 0x02,
    R_LSR = 0x03,
    R_TXRX = 0x04,
    R_IER = 0x05,
    R_ISR = 0x06,
    R_FCR = 0x07,
    R_MCR = 0x08,
    R_MSR = 0x09,
    R_SPR = 0x0A,
    R_DLL = 0x10,
    R_DLM = 0x11,
    R_EFR = 0x12,
    R_XON1 = 0x13,
    R_XON2 = 0x14,
    R_XOFF1 = 0x15,
    R_XOFF2 = 0x16,
    R_GLV = 0x17,
    R_PLR = 0x18,
    R_FLRL = 0x19,
    R_FLRH = 0x1A,
    R_CLK = 0x1B,
    R_IR = 0x1C,
    R_GP = 0x1D,
    R_TTL = 0x1E,
    R_REV = 0x1F,
  };
  
  void writeReg(uint8_t port, Reg reg, uint8_t val);
  uint8_t readReg(uint8_t port, Reg reg);
  void selectPort(uint8_t port);
};

}  // namespace base