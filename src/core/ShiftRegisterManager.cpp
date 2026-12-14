#include "core/ShiftRegisterManager.hpp"

#include <Arduino.h>

#include "base/board_config.h"

namespace base {

void ShiftRegisterManager::apply(const std::vector<ShiftRegisterConfig>& cfg) {
  cfg_ = cfg;
  for (const ShiftRegisterConfig& c : cfg_) {
    if (c.latchPin == 0) {
      continue;
    }
    pinMode(BASE_SPI_MOSI, c.type == "74HC165" ? INPUT : OUTPUT);
    pinMode(BASE_SPI_SCK, OUTPUT);
    pinMode(c.latchPin, OUTPUT);
  }
}

bool ShiftRegisterManager::hasOutput() const {
  for (const ShiftRegisterConfig& c : cfg_) {
    if (c.type != "74HC165" && c.latchPin != 0) return true;
  }
  return false;
}

bool ShiftRegisterManager::hasInput() const {
  for (const ShiftRegisterConfig& c : cfg_) {
    if (c.type == "74HC165" && c.latchPin != 0) return true;
  }
  return false;
}

void ShiftRegisterManager::writeByte(uint8_t value) {
  for (const ShiftRegisterConfig& c : cfg_) {
    if (c.type == "74HC165" || c.latchPin == 0) {
      continue;
    }
    digitalWrite(c.latchPin, LOW);
    shiftOut(BASE_SPI_MOSI, BASE_SPI_SCK, MSBFIRST, value);
    digitalWrite(c.latchPin, HIGH);
  }
}

uint8_t ShiftRegisterManager::readByte() {
  for (const ShiftRegisterConfig& c : cfg_) {
    if (c.type != "74HC165" || c.latchPin == 0) {
      continue;
    }
    digitalWrite(c.latchPin, LOW);  // SH/LD: carga en paralelo
    delayMicroseconds(5);
    digitalWrite(c.latchPin, HIGH);
    return shiftIn(BASE_SPI_MOSI, BASE_SPI_SCK, MSBFIRST);
  }
  return 0;
}

uint16_t ShiftRegisterManager::readWord() {
  // Lee 2 bytes (16 bits) de cascada de 74HC165
  for (const ShiftRegisterConfig& c : cfg_) {
    if (c.type != "74HC165" && c.type != "74HC165_CASCADE") continue;
    if (c.latchPin == 0) continue;
    if (c.cascadeCount < 2) continue;
    
    digitalWrite(c.latchPin, LOW);
    delayMicroseconds(5);
    digitalWrite(c.latchPin, HIGH);
    
    uint16_t result = 0;
    result = shiftIn(BASE_SPI_MOSI, BASE_SPI_SCK, MSBFIRST);
    result = (result << 8) | shiftIn(BASE_SPI_MOSI, BASE_SPI_SCK, MSBFIRST);
    return result;
  }
  return 0;
}

uint32_t ShiftRegisterManager::readDword() {
  // Lee 4 bytes (32 bits) de cascada de 74HC165
  for (const ShiftRegisterConfig& c : cfg_) {
    if (c.type != "74HC165" && c.type != "74HC165_CASCADE") continue;
    if (c.latchPin == 0) continue;
    if (c.cascadeCount < 4) continue;
    
    digitalWrite(c.latchPin, LOW);
    delayMicroseconds(5);
    digitalWrite(c.latchPin, HIGH);
    
    uint32_t result = 0;
    result = shiftIn(BASE_SPI_MOSI, BASE_SPI_SCK, MSBFIRST);
    result = (result << 8) | shiftIn(BASE_SPI_MOSI, BASE_SPI_SCK, MSBFIRST);
    result = (result << 8) | shiftIn(BASE_SPI_MOSI, BASE_SPI_SCK, MSBFIRST);
    result = (result << 8) | shiftIn(BASE_SPI_MOSI, BASE_SPI_SCK, MSBFIRST);
    return result;
  }
  return 0;
}

std::vector<uint8_t> ShiftRegisterManager::readCascade() {
  // Lee N bytes según cascadeCount
  std::vector<uint8_t> result;
  for (const ShiftRegisterConfig& c : cfg_) {
    if (c.type != "74HC165" && c.type != "74HC165_CASCADE") continue;
    if (c.latchPin == 0) continue;
    
    digitalWrite(c.latchPin, LOW);
    delayMicroseconds(5);
    digitalWrite(c.latchPin, HIGH);
    
    uint8_t count = c.cascadeCount > 0 ? c.cascadeCount : 1;
    count = (count > 8) ? 8 : count;  // Máximo 8 chips
    
    result.reserve(count);
    for (uint8_t i = 0; i < count; ++i) {
      result.push_back(shiftIn(BASE_SPI_MOSI, BASE_SPI_SCK, MSBFIRST));
    }
    break;  // Solo el primer 74HC165 configurado
  }
  return result;
}

}  // namespace base
