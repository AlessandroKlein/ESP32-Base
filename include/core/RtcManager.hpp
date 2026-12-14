#pragma once

#include <cstdint>
#include <ctime>

#include "core/ConfigManager.hpp"

// =============================================================================
// ESP32-Base — Gestor de RTC (DS3231, DS3234, PCF2129, DS1305, DS1302)
// =============================================================================
// RTC con soporte para I²C y SPI. La implementación usa drivers nativos
// bit-banged para no depender de librerías externas.

namespace base {

class RtcManager {
public:
  void apply(const RtcConfig& cfg);
  bool begin();
  bool setTime(time_t epoch);
  time_t getTime();
  float getTemperature();  // DS3231/DS3234/PCF2129
  bool setAlarm(time_t epoch, uint8_t match);  // match: 0=seg, 1=min, 2=hora, 3=día
  void disableAlarm();
  bool isRunning() const;
  const RtcConfig& config() const { return cfg_; }
  bool ready() const { return ready_; }

private:
  RtcConfig cfg_;
  bool ready_ = false;
  
  // Helpers específicos por chip
  bool beginDs3231();
  bool beginDs3234();
  bool beginPcf2129();
  bool beginDs1305();
  bool beginDs1302();
  
  time_t readDs3231();
  time_t readDs3234();
  time_t readPcf2129();
  time_t readDs1305();
  time_t readDs1302();
  
  bool writeDs3231(time_t epoch);
  bool writeDs3234(time_t epoch);
  bool writePcf2129(time_t epoch);
  bool writeDs1305(time_t epoch);
  bool writeDs1302(time_t epoch);
  
  float readTempDs3231();
  float readTempDs3234();
  float readTempPcf2129();
  
  // SPI helpers
  uint8_t spiTransfer(uint8_t data);
  void spiWriteReg(uint8_t reg, uint8_t val);
  uint8_t spiReadReg(uint8_t reg);
  
  // I²C helpers
  uint8_t i2cReadReg(uint8_t reg);
  void i2cWriteReg(uint8_t reg, uint8_t val);
  
  // DS1302 3-wire helpers
  void ds1302Write(uint8_t cmd, uint8_t data);
  uint8_t ds1302Read(uint8_t cmd);
  
  // Utilidades
  uint8_t bcd2bin(uint8_t val) const { return (val >> 4) * 10 + (val & 0x0F); }
  uint8_t bin2bcd(uint8_t val) const { return ((val / 10) << 4) | (val % 10); }
};

}  // namespace base