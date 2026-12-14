#include "core/AdcSpiManager.hpp"

#include "base/board_config.h"

#if BASE_USE_MCP3008 || BASE_USE_MCP3208

#include <Arduino.h>
#include <SPI.h>

namespace base {

void AdcSpiManager::apply(const AdcSpiConfig& cfg) {
  cfg_ = cfg;
  ready_ = false;
  
  if (cfg_.enabled && cfg_.csPin != 0 && cfg_.type != AdcSpiType::NONE) {
    pinMode(cfg_.csPin, OUTPUT);
    digitalWrite(cfg_.csPin, HIGH);
    SPI.begin();
    ready_ = true;
  }
}

int16_t AdcSpiManager::readChannel(uint8_t channel) {
  if (!ready_ || channel > 7) return 0;
  
  if (cfg_.channels[channel] == 0) return 0;  // Canal no habilitado
  
  switch (cfg_.type) {
    case AdcSpiType::MCP3008:
      return readMcp3008(channel);
    case AdcSpiType::MCP3208:
      return readMcp3208(channel);
    default:
      return 0;
  }
}

float AdcSpiManager::readVoltage(uint8_t channel) {
  int16_t raw = readChannel(channel);
  if (raw == 0 && cfg_.channels[channel] == 0) return 0.0f;
  
  float maxVal = (cfg_.type == AdcSpiType::MCP3208) ? 4095.0f : 1023.0f;
  return (static_cast<float>(raw) / maxVal) * cfg_.vref;
}

int16_t AdcSpiManager::readMcp3008(uint8_t channel) {
  // MCP3008: 10-bit
  // Comando: 0b00000001 (start bit) + SGL/DIF + D2 + D1 + D0 + 0 + 0 + 0
  // Byte 1: 0x01 (start)
  // Byte 2: 0x80 | (channel << 4)  -> SGL=1, D2=channel bit 2, D1=channel bit 1, D0=channel bit 0
  // Byte 3: 0x00 (dummy)
  
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE0));
  digitalWrite(cfg_.csPin, LOW);
  
  SPI.transfer(0x01);                                    // Start bit
  uint8_t msb = SPI.transfer(0x80 | (channel << 4));    // SGL + channel
  uint8_t lsb = SPI.transfer(0x00);                      // Dummy
  
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  
  // Resultado: 10 bits = (msb & 0x03) << 8 | lsb
  return ((msb & 0x03) << 8) | lsb;
}

int16_t AdcSpiManager::readMcp3208(uint8_t channel) {
  // MCP3208: 12-bit
  // Comando similar pero resultado es 12 bits
  // Byte 1: 0x01 (start)
  // Byte 2: 0x80 | (channel << 4)  -> SGL=1 + channel
  // Byte 3: 0x00 (dummy)
  
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE0));
  digitalWrite(cfg_.csPin, LOW);
  
  SPI.transfer(0x01);                                    // Start bit
  uint8_t msb = SPI.transfer(0x80 | (channel << 4));    // SGL + channel
  uint8_t lsb = SPI.transfer(0x00);                      // Dummy
  
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  
  // Resultado: 12 bits = (msb & 0x0F) << 8 | lsb
  return ((msb & 0x0F) << 8) | lsb;
}

}  // namespace base

#endif  // BASE_USE_MCP3008 || BASE_USE_MCP3208