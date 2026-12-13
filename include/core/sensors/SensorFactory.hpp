// =============================================================================
// ESP32-Base — Universal Sensor Factory
// =============================================================================
// Template para que proyectos dominio (SEMA, Invernadero, etc.) registren sus
// sensores con validación compile-time y catálogo web automático.
// =============================================================================

#pragma once

#include <cstdint>
#include "core/ConfigManager.hpp"
#include "core/sensors/Sensor.hpp"

namespace base {

// =============================================================================
// Información de modelo de sensor (para catálogo web y validación)
// =============================================================================
struct SensorModelInfo {
  const char* model;            // Identificador único (ej: "BME280")
  const char* displayName;      // Nombre legible (ej: "BME280")
  const char* interface;        // "i2c", "spi", "uart", "1w", "ana", "pulse"
  const char* description;      // Descripción para UI
  bool multiChannel;            // true si permite múltiples instancias en mismo bus
  uint8_t defaultI2CAddr;       // 0 si no aplica
  bool configurableAddr;        // true si dirección I2C configurable
  const char* measures;         // CSV de magnitudes (ej: "temperature,humidity,pressure")
};

// =============================================================================
// Interfaz que debe implementar el dominio
// =============================================================================
class IDomainSensorFactory {
public:
  virtual ~IDomainSensorFactory() = default;
  
  // Crear instancia de sensor (delega a implementación dominio)
  virtual Sensor* create(const SensorSpec& spec) = 0;
  
  // Catálogo de modelos conocidos (para web UI)
  virtual const SensorModelInfo* getModelCatalog(uint8_t& count) const = 0;
  
  // Validar un spec individual
  virtual bool validateSpec(const SensorSpec& spec, String* errorOut) const = 0;
  
  // Validar configuración completa (grupos mutuamente excluyentes, etc.)
  virtual bool validateSensorGroup(const std::vector<SensorSpec>& specs, String* errorOut) const = 0;
};

// =============================================================================
// Factory base template — uso: base::SensorFactoryBase<MiFactory>::create(spec)
// =============================================================================
template <typename DomainFactory>
class SensorFactoryBase {
public:
  static Sensor* create(const SensorSpec& spec) {
    return DomainFactory::instance().create(spec);
  }
  
  static const SensorModelInfo* getModelCatalog(uint8_t& count) {
    return DomainFactory::instance().getModelCatalog(count);
  }
  
  static bool validateSpec(const SensorSpec& spec, String* errorOut) {
    return DomainFactory::instance().validateSpec(spec, errorOut);
  }
  
  static bool validateSensorGroup(const std::vector<SensorSpec>& specs, String* errorOut) {
    return DomainFactory::instance().validateSensorGroup(specs, errorOut);
  }
};

}  // namespace base