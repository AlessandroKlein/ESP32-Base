#include "core/RtcManager.hpp"

#include "base/board_config.h"

#if BASE_USE_RTC_DS3234 || BASE_USE_RTC_PCF2129 || BASE_USE_RTC_DS1305 || BASE_USE_RTC_DS1302 || BASE_USE_RTC_DS3231

#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>

namespace base {

void RtcManager::apply(const RtcConfig& cfg) {
  cfg_ = cfg;
  ready_ = false;
}

bool RtcManager::begin() {
  if (!cfg_.enabled || cfg_.type == RtcType::NONE) {
    return false;
  }
  
  bool ok = false;
  switch (cfg_.type) {
    case RtcType::DS3231_I2C:
      ok = beginDs3231();
      break;
    case RtcType::DS3234_SPI:
      ok = beginDs3234();
      break;
    case RtcType::PCF2129_SPI:
      ok = beginPcf2129();
      break;
    case RtcType::DS1305_SPI:
      ok = beginDs1305();
      break;
    case RtcType::DS1302_SPI:
      ok = beginDs1302();
      break;
    default:
      ok = false;
  }
  ready_ = ok;
  return ok;
}

bool RtcManager::setTime(time_t epoch) {
  if (!ready_) return false;
  
  struct tm* tm = gmtime(&epoch);
  if (!tm) return false;
  
  switch (cfg_.type) {
    case RtcType::DS3231_I2C:
      return writeDs3231(epoch);
    case RtcType::DS3234_SPI:
      return writeDs3234(epoch);
    case RtcType::PCF2129_SPI:
      return writePcf2129(epoch);
    case RtcType::DS1305_SPI:
      return writeDs1305(epoch);
    case RtcType::DS1302_SPI:
      return writeDs1302(epoch);
    default:
      return false;
  }
}

time_t RtcManager::getTime() {
  if (!ready_) return 0;
  
  switch (cfg_.type) {
    case RtcType::DS3231_I2C:
      return readDs3231();
    case RtcType::DS3234_SPI:
      return readDs3234();
    case RtcType::PCF2129_SPI:
      return readPcf2129();
    case RtcType::DS1305_SPI:
      return readDs1305();
    case RtcType::DS1302_SPI:
      return readDs1302();
    default:
      return 0;
  }
}

float RtcManager::getTemperature() {
  if (!ready_) return NAN;
  
  switch (cfg_.type) {
    case RtcType::DS3231_I2C:
      return readTempDs3231();
    case RtcType::DS3234_SPI:
      return readTempDs3234();
    case RtcType::PCF2129_SPI:
      return readTempPcf2129();
    default:
      return NAN;
  }
}

bool RtcManager::setAlarm(time_t epoch, uint8_t match) {
  // Implementación básica - se puede expandir según chip
  (void)epoch;
  (void)match;
  return false;
}

void RtcManager::disableAlarm() {
  // Implementación básica
}

bool RtcManager::isRunning() const {
  return ready_;
}

// ===== DS3231 I²C =====

bool RtcManager::beginDs3231() {
  Wire.begin();
  // Verificar presencia en 0x68
  Wire.beginTransmission(cfg_.i2cAddress);
  return Wire.endTransmission() == 0;
}

time_t RtcManager::readDs3231() {
  Wire.beginTransmission(cfg_.i2cAddress);
  Wire.write(0x00);  // Registro de segundos
  Wire.endTransmission();
  Wire.requestFrom(cfg_.i2cAddress, 7);
  if (Wire.available() < 7) return 0;
  
  uint8_t sec = bcd2bin(Wire.read() & 0x7F);
  uint8_t min = bcd2bin(Wire.read());
  uint8_t hour = bcd2bin(Wire.read() & 0x3F);
  Wire.read(); // día de semana
  uint8_t day = bcd2bin(Wire.read());
  uint8_t month = bcd2bin(Wire.read());
  uint8_t year = bcd2bin(Wire.read());
  
  struct tm tm = {0};
  tm.tm_sec = sec;
  tm.tm_min = min;
  tm.tm_hour = hour;
  tm.tm_mday = day;
  tm.tm_mon = month - 1;
  tm.tm_year = year + 100;  // 2000-based
  tm.tm_isdst = 0;
  
  return mktime(&tm);
}

bool RtcManager::writeDs3231(time_t epoch) {
  struct tm* tm = gmtime(&epoch);
  if (!tm) return false;
  
  Wire.beginTransmission(cfg_.i2cAddress);
  Wire.write(0x00);
  Wire.write(bin2bcd(tm->tm_sec));
  Wire.write(bin2bcd(tm->tm_min));
  Wire.write(bin2bcd(tm->tm_hour));
  Wire.write(bin2bcd(tm->tm_wday + 1));
  Wire.write(bin2bcd(tm->tm_mday));
  Wire.write(bin2bcd(tm->tm_mon + 1));
  Wire.write(bin2bcd(tm->tm_year - 100));
  return Wire.endTransmission() == 0;
}

float RtcManager::readTempDs3231() {
  Wire.beginTransmission(cfg_.i2cAddress);
  Wire.write(0x11);  // Registro de temperatura MSB
  Wire.endTransmission();
  Wire.requestFrom(cfg_.i2cAddress, 2);
  if (Wire.available() < 2) return NAN;
  
  int8_t msb = Wire.read();
  uint8_t lsb = Wire.read();
  return msb + (lsb >> 6) * 0.25f;
}

// ===== DS3234 SPI =====

bool RtcManager::beginDs3234() {
  if (cfg_.csPin == 0) return false;
  pinMode(cfg_.csPin, OUTPUT);
  digitalWrite(cfg_.csPin, HIGH);
  SPI.begin();
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE1));
  
  // Leer registro de control para verificar
  uint8_t ctrl = spiReadReg(0x0E);
  SPI.endTransaction();
  return true;  // Si SPI responde, asumimos que está presente
}

time_t RtcManager::readDs3234() {
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE1));
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(0x00);  // Registro de segundos (read)
  uint8_t sec = bcd2bin(SPI.transfer(0x00) & 0x7F);
  uint8_t min = bcd2bin(SPI.transfer(0x00));
  uint8_t hour = bcd2bin(SPI.transfer(0x00) & 0x3F);
  SPI.transfer(0x00); // día de semana
  uint8_t day = bcd2bin(SPI.transfer(0x00));
  uint8_t month = bcd2bin(SPI.transfer(0x00));
  uint8_t year = bcd2bin(SPI.transfer(0x00));
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  
  struct tm tm = {0};
  tm.tm_sec = sec;
  tm.tm_min = min;
  tm.tm_hour = hour;
  tm.tm_mday = day;
  tm.tm_mon = month - 1;
  tm.tm_year = year + 100;
  tm.tm_isdst = 0;
  return mktime(&tm);
}

bool RtcManager::writeDs3234(time_t epoch) {
  struct tm* tm = gmtime(&epoch);
  if (!tm) return false;
  
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE1));
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(0x80);  // Registro de segundos (write)
  SPI.transfer(bin2bcd(tm->tm_sec));
  SPI.transfer(bin2bcd(tm->tm_min));
  SPI.transfer(bin2bcd(tm->tm_hour));
  SPI.transfer(bin2bcd(tm->tm_wday + 1));
  SPI.transfer(bin2bcd(tm->tm_mday));
  SPI.transfer(bin2bcd(tm->tm_mon + 1));
  SPI.transfer(bin2bcd(tm->tm_year - 100));
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  return true;
}

float RtcManager::readTempDs3234() {
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE1));
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(0x11);  // Temp MSB
  int8_t msb = SPI.transfer(0x00);
  uint8_t lsb = SPI.transfer(0x00);
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  return msb + (lsb >> 6) * 0.25f;
}

// ===== PCF2129/PCF2127 SPI =====

bool RtcManager::beginPcf2129() {
  if (cfg_.csPin == 0) return false;
  pinMode(cfg_.csPin, OUTPUT);
  digitalWrite(cfg_.csPin, HIGH);
  SPI.begin();
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE0));
  
  // PCF2129: leer registro de control 1 (0x00)
  uint8_t ctrl = spiReadReg(0x00);
  SPI.endTransaction();
  return true;
}

time_t RtcManager::readPcf2129() {
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE0));
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(0x02);  // Segundo registro (read)
  uint8_t sec = bcd2bin(SPI.transfer(0x00) & 0x7F);
  uint8_t min = bcd2bin(SPI.transfer(0x00));
  uint8_t hour = bcd2bin(SPI.transfer(0x00) & 0x3F);
  uint8_t day = bcd2bin(SPI.transfer(0x00));
  uint8_t wday = bcd2bin(SPI.transfer(0x00)); // no usado
  uint8_t month = bcd2bin(SPI.transfer(0x00));
  uint8_t year = bcd2bin(SPI.transfer(0x00));
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  
  struct tm tm = {0};
  tm.tm_sec = sec;
  tm.tm_min = min;
  tm.tm_hour = hour;
  tm.tm_mday = day;
  tm.tm_mon = month - 1;
  tm.tm_year = year + 100;
  tm.tm_isdst = 0;
  return mktime(&tm);
}

bool RtcManager::writePcf2129(time_t epoch) {
  struct tm* tm = gmtime(&epoch);
  if (!tm) return false;
  
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE0));
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(0x82);  // Segundo registro (write)
  SPI.transfer(bin2bcd(tm->tm_sec));
  SPI.transfer(bin2bcd(tm->tm_min));
  SPI.transfer(bin2bcd(tm->tm_hour));
  SPI.transfer(bin2bcd(tm->tm_mday));
  SPI.transfer(bin2bcd(tm->tm_wday + 1));
  SPI.transfer(bin2bcd(tm->tm_mon + 1));
  SPI.transfer(bin2bcd(tm->tm_year - 100));
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  return true;
}

float RtcManager::readTempPcf2129() {
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE0));
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(0x0F);  // Temp MSB (0x0F para PCF2129)
  int8_t msb = SPI.transfer(0x00);
  uint8_t lsb = SPI.transfer(0x00);
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  // PCF2129: temp = msb + (lsb >> 6) * 0.25
  return msb + (lsb >> 6) * 0.25f;
}

// ===== DS1305/DS1306 SPI =====

bool RtcManager::beginDs1305() {
  if (cfg_.csPin == 0) return false;
  pinMode(cfg_.csPin, OUTPUT);
  digitalWrite(cfg_.csPin, HIGH);
  SPI.begin();
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE1));
  
  // DS1305: leer registro de control (0x0F)
  uint8_t ctrl = spiReadReg(0x0F);
  SPI.endTransaction();
  return true;
}

time_t RtcManager::readDs1305() {
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE1));
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(0x00);  // Segundo (read)
  uint8_t sec = bcd2bin(SPI.transfer(0x00) & 0x7F);
  uint8_t min = bcd2bin(SPI.transfer(0x00));
  uint8_t hour = bcd2bin(SPI.transfer(0x00) & 0x3F);
  SPI.transfer(0x00); // día de semana
  uint8_t day = bcd2bin(SPI.transfer(0x00));
  uint8_t month = bcd2bin(SPI.transfer(0x00));
  uint8_t year = bcd2bin(SPI.transfer(0x00));
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  
  struct tm tm = {0};
  tm.tm_sec = sec;
  tm.tm_min = min;
  tm.tm_hour = hour;
  tm.tm_mday = day;
  tm.tm_mon = month - 1;
  tm.tm_year = year + 100;
  tm.tm_isdst = 0;
  return mktime(&tm);
}

bool RtcManager::writeDs1305(time_t epoch) {
  struct tm* tm = gmtime(&epoch);
  if (!tm) return false;
  
  SPI.beginTransaction(SPISettings(cfg_.spiClock, MSBFIRST, SPI_MODE1));
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(0x80);  // Segundo (write)
  SPI.transfer(bin2bcd(tm->tm_sec));
  SPI.transfer(bin2bcd(tm->tm_min));
  SPI.transfer(bin2bcd(tm->tm_hour));
  SPI.transfer(bin2bcd(tm->tm_wday + 1));
  SPI.transfer(bin2bcd(tm->tm_mday));
  SPI.transfer(bin2bcd(tm->tm_mon + 1));
  SPI.transfer(bin2bcd(tm->tm_year - 100));
  digitalWrite(cfg_.csPin, HIGH);
  SPI.endTransaction();
  return true;
}

// ===== DS1302 3-wire =====

bool RtcManager::beginDs1302() {
  if (cfg_.rstPin == 0 || cfg_.clkPin == 0 || cfg_.datPin == 0) return false;
  pinMode(cfg_.rstPin, OUTPUT);
  pinMode(cfg_.clkPin, OUTPUT);
  pinMode(cfg_.datPin, OUTPUT);
  digitalWrite(cfg_.rstPin, LOW);
  digitalWrite(cfg_.clkPin, LOW);
  
  // Deshabilitar write protection
  ds1302Write(0x8E, 0x00);
  // Verificar que el oscilador está corriendo
  uint8_t sec = ds1302Read(0x81);
  return (sec & 0x80) == 0;  // CH bit = 0 significa corriendo
}

time_t RtcManager::readDs1302() {
  uint8_t sec = bcd2bin(ds1302Read(0x81) & 0x7F);
  uint8_t min = bcd2bin(ds1302Read(0x83));
  uint8_t hour = bcd2bin(ds1302Read(0x85) & 0x3F);
  uint8_t day = bcd2bin(ds1302Read(0x87));
  uint8_t month = bcd2bin(ds1302Read(0x89));
  uint8_t year = bcd2bin(ds1302Read(0x8D));
  
  struct tm tm = {0};
  tm.tm_sec = sec;
  tm.tm_min = min;
  tm.tm_hour = hour;
  tm.tm_mday = day;
  tm.tm_mon = month - 1;
  tm.tm_year = year + 100;
  tm.tm_isdst = 0;
  return mktime(&tm);
}

bool RtcManager::writeDs1302(time_t epoch) {
  struct tm* tm = gmtime(&epoch);
  if (!tm) return false;
  
  ds1302Write(0x80, bin2bcd(tm->tm_sec));
  ds1302Write(0x82, bin2bcd(tm->tm_min));
  ds1302Write(0x84, bin2bcd(tm->tm_hour));
  ds1302Write(0x86, bin2bcd(tm->tm_wday + 1));
  ds1302Write(0x88, bin2bcd(tm->tm_mday));
  ds1302Write(0x8A, bin2bcd(tm->tm_mon + 1));
  ds1302Write(0x8C, bin2bcd(tm->tm_year - 100));
  return true;
}

// ===== SPI Helpers =====

uint8_t RtcManager::spiTransfer(uint8_t data) {
  return SPI.transfer(data);
}

void RtcManager::spiWriteReg(uint8_t reg, uint8_t val) {
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(reg | 0x80);  // Write bit
  SPI.transfer(val);
  digitalWrite(cfg_.csPin, HIGH);
}

uint8_t RtcManager::spiReadReg(uint8_t reg) {
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(reg & 0x7F);  // Read bit
  uint8_t val = SPI.transfer(0x00);
  digitalWrite(cfg_.csPin, HIGH);
  return val;
}

// ===== I²C Helpers =====

uint8_t RtcManager::i2cReadReg(uint8_t reg) {
  Wire.beginTransmission(cfg_.i2cAddress);
  Wire.write(reg);
  Wire.endTransmission();
  Wire.requestFrom(cfg_.i2cAddress, 1);
  return Wire.available() ? Wire.read() : 0;
}

void RtcManager::i2cWriteReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(cfg_.i2cAddress);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// ===== DS1302 3-wire Helpers =====

void RtcManager::ds1302Write(uint8_t cmd, uint8_t data) {
  digitalWrite(cfg_.rstPin, HIGH);
  delayMicroseconds(4);
  
  // Enviar comando
  for (int i = 0; i < 8; i++) {
    digitalWrite(cfg_.datPin, (cmd >> i) & 1);
    digitalWrite(cfg_.clkPin, HIGH);
    delayMicroseconds(1);
    digitalWrite(cfg_.clkPin, LOW);
    delayMicroseconds(1);
  }
  
  // Enviar datos
  for (int i = 0; i < 8; i++) {
    digitalWrite(cfg_.datPin, (data >> i) & 1);
    digitalWrite(cfg_.clkPin, HIGH);
    delayMicroseconds(1);
    digitalWrite(cfg_.clkPin, LOW);
    delayMicroseconds(1);
  }
  
  digitalWrite(cfg_.rstPin, LOW);
}

uint8_t RtcManager::ds1302Read(uint8_t cmd) {
  digitalWrite(cfg_.rstPin, HIGH);
  delayMicroseconds(4);
  
  // Enviar comando
  for (int i = 0; i < 8; i++) {
    digitalWrite(cfg_.datPin, (cmd >> i) & 1);
    digitalWrite(cfg_.clkPin, HIGH);
    delayMicroseconds(1);
    digitalWrite(cfg_.clkPin, LOW);
    delayMicroseconds(1);
  }
  
  // Cambiar a input para leer
  pinMode(cfg_.datPin, INPUT);
  uint8_t data = 0;
  for (int i = 0; i < 8; i++) {
    digitalWrite(cfg_.clkPin, HIGH);
    delayMicroseconds(1);
    if (digitalRead(cfg_.datPin)) data |= (1 << i);
    digitalWrite(cfg_.clkPin, LOW);
    delayMicroseconds(1);
  }
  pinMode(cfg_.datPin, OUTPUT);
  
  digitalWrite(cfg_.rstPin, LOW);
  return data;
}

}  // namespace base

#endif  // BASE_USE_RTC_DS3234 || BASE_USE_RTC_PCF2129 || BASE_USE_RTC_DS1305 || BASE_USE_RTC_DS1302 || BASE_USE_RTC_DS3231