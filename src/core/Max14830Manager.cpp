#include "core/Max14830Manager.hpp"

#include "base/board_config.h"

#if BASE_USE_MAX14830
#include <Arduino.h>
#include <SPI.h>

namespace base {

void Max14830Manager::apply(const Config& cfg) {
  cfg_ = cfg;
  ready_ = false;
  
  if (cfg_.csPin == 0) {
    return;  // sin chip conectado
  }
  
  // Inicializar SPI si no lo está
  SPI.begin(BASE_SPI_SCK, BASE_SPI_MISO, BASE_SPI_MOSI);
  
  // Configurar CS pin
  pinMode(cfg_.csPin, OUTPUT);
  digitalWrite(cfg_.csPin, HIGH);
  
  // Reset del MAX14830 (modo global)
  writeReg(0, R_MODE1, 0x01);  // Global reset
  delay(10);
  writeReg(0, R_MODE1, 0x00);  // Clear reset
  delay(10);
  
  // Verificar que el chip responde (leer REV register)
  uint8_t rev = readReg(0, R_REV);
  if (rev == 0xFF || rev == 0x00) {
    // Chip no responde
    return;
  }
  
  // Configurar cada puerto
  for (uint8_t port = 0; port < 4; ++port) {
    if (cfg_.portModes[port] == 0) continue;
    
    selectPort(port);
    
    // Reset del puerto
    writeReg(port, R_MODE1, 0x01);
    delay(1);
    writeReg(port, R_MODE1, 0x00);
    delay(1);
    
    // Configurar FIFO (habilitar, limpiar)
    writeReg(port, R_FCR, 0x07);  // Habilitar FIFO, limpiar TX y RX
    
    // Configurar LCR: 8N1, acceso a divisor
    writeReg(port, R_LCR, 0x83);  // DLAB=1, 8 bits, sin paridad, 1 stop
    
    // Configurar baudrate
    setBaudrate(port, cfg_.baudrate);
    
    // LCR sin DLAB
    writeReg(port, R_LCR, 0x03);  // 8N1
    
    // Configurar MCR: RTS/DTR activos, auto-flow control off
    writeReg(port, R_MCR, 0x03);  // RTS=1, DTR=1
    
    // Habilitar interrupciones (RX available)
    writeReg(port, R_IER, 0x01);
  }
  
  ready_ = true;
}

void Max14830Manager::selectPort(uint8_t port) {
  // El MAX14830 usa el bit 6-7 del registro MODE1 para seleccionar puerto
  // Pero la forma correcta es escribir al registro PLR (Port Location Register)
  // o usar Global IR register. Según datasheet:
  // Se selecciona puerto escribiendo a R_MODE1 con bits PORTSEL[1:0] en bits 6-7
  // O se usa el registro IR (Interrupt Register) que tiene PORTSEL
  
  // Método: escribir a R_MODE1 con PORTSEL
  uint8_t mode1 = readReg(0, R_MODE1);
  mode1 &= 0x3F;  // Limpiar bits 6-7
  mode1 |= (port & 0x03) << 6;  // Set PORTSEL
  writeReg(0, R_MODE1, mode1);
}

void Max14830Manager::writeReg(uint8_t port, Reg reg, uint8_t val) {
  // Para registros globales (port 0), escribir directo
  // Para registros de puerto, primero seleccionar puerto
  if (port > 0) {
    selectPort(port);
  }
  
  // Escribir registro: CS bajo, enviar dirección con bit 7=0 (write), luego dato
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(reg & 0x7F);  // Dirección con bit 7=0 para write
  SPI.transfer(val);
  digitalWrite(cfg_.csPin, HIGH);
}

uint8_t Max14830Manager::readReg(uint8_t port, Reg reg) {
  if (port > 0) {
    selectPort(port);
  }
  
  digitalWrite(cfg_.csPin, LOW);
  SPI.transfer(reg | 0x80);  // Dirección con bit 7=1 para read
  uint8_t val = SPI.transfer(0x00);
  digitalWrite(cfg_.csPin, HIGH);
  return val;
}

bool Max14830Manager::setBaudrate(uint8_t port, uint32_t baud) {
  if (baud == 0) return false;
  
  selectPort(port);
  
  // Calcular divisor: DIV = CLK / (16 * baud)
  // MAX14830 tiene clock interno de 14.7456 MHz típico
  const uint32_t clk = 14745600UL;
  uint16_t div = clk / (16 * baud);
  
  if (div < 1) div = 1;
  if (div > 65535) div = 65535;
  
  // Poner DLAB=1
  uint8_t lcr = readReg(port, R_LCR);
  writeReg(port, R_LCR, lcr | 0x80);
  
  // Escribir divisor
  writeReg(port, R_DLL, div & 0xFF);
  writeReg(port, R_DLM, (div >> 8) & 0xFF);
  
  // Quitar DLAB
  writeReg(port, R_LCR, lcr & 0x7F);
  
  return true;
}

size_t Max14830Manager::write(uint8_t port, const uint8_t* buf, size_t len) {
  if (!ready_ || port >= 4 || buf == nullptr) return 0;
  if (cfg_.portModes[port] == 0) return 0;
  
  selectPort(port);
  size_t written = 0;
  
  for (size_t i = 0; i < len; ++i) {
    // Verificar que TX FIFO no está lleno (LSR bit 5 = THRE)
    uint8_t lsr = readReg(port, R_LSR);
    if (lsr & 0x20) {  // THRE = Transmitter Holding Register Empty
      writeReg(port, R_TXRX, buf[i]);
      ++written;
    } else {
      break;  // FIFO lleno
    }
  }
  
  return written;
}

int Max14830Manager::available(uint8_t port) {
  if (!ready_ || port >= 4) return 0;
  if (cfg_.portModes[port] == 0) return 0;
  
  selectPort(port);
  
  // FLR (FIFO Level Register) da bytes disponibles en RX
  // FLR es de 16 bits (FLRL + FLRH)
  uint8_t flrl = readReg(port, R_FLRL);
  uint8_t flrh = readReg(port, R_FLRH);
  return (flrh << 8) | flrl;
}

int Max14830Manager::read(uint8_t port) {
  if (!ready_ || port >= 4) return -1;
  if (cfg_.portModes[port] == 0) return -1;
  
  selectPort(port);
  
  // Verificar si hay datos (LSR bit 0 = DR - Data Ready)
  uint8_t lsr = readReg(port, R_LSR);
  if (lsr & 0x01) {
    return readReg(port, R_TXRX);
  }
  return -1;
}

}  // namespace base
#endif  // BASE_USE_MAX14830