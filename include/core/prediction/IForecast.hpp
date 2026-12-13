// =============================================================================
// ESP32-Base — Interfaz Universal de Pronóstico
// =============================================================================
// Implementación en dominio (SEMA, Invernadero, etc.)
// =============================================================================

#pragma once

#include <cstdint>
#include <cstring>

namespace base {

// Magnitudes soportadas por defecto
enum class ForecastMeasurement : uint8_t {
  Temperature = 0,
  Humidity,
  Pressure,
  WindSpeed,
  WindDirection,
  Rain,
  CO2,
  PM25,
  PM10,
  Count
};

// =============================================================================
// Interfaz genérica para pronóstico
// =============================================================================
class IForecast {
public:
  virtual ~IForecast() = default;
  
  // Añadir muestra (timestamp epoch UTC, valor en unidad canónica)
  virtual void addSample(const char* measurement, uint32_t ts, float value) = 0;
  
  // Predecir: devuelve false si no hay datos suficientes
  // horizonHours: 1..24 (o más si implementación lo soporta)
  // value: valor predicho en misma unidad que muestras
  // confidence: 0.0..1.0
  virtual bool predict(const char* measurement, uint32_t horizonHours,
                       float& value, float& confidence) = 0;
  
  // Resetear estado
  virtual void reset() = 0;
  
  // Diagnóstico
  virtual uint8_t sampleCount(const char* measurement) const = 0;
  
  // Persistencia opcional (NVS)
  virtual bool saveState() { return false; }
  virtual bool loadState() { return false; }
  
  // Helpers
  static ForecastMeasurement toMeasurement(const char* name);
  static const char* toString(ForecastMeasurement m);

protected:
  // Conversión nombre -> enum
  static ForecastMeasurement parseMeasurement(const char* name) {
    if (!name) return ForecastMeasurement::Count;
    if (strcmp(name, "temperature") == 0) return ForecastMeasurement::Temperature;
    if (strcmp(name, "humidity") == 0) return ForecastMeasurement::Humidity;
    if (strcmp(name, "pressure") == 0) return ForecastMeasurement::Pressure;
    if (strcmp(name, "wind_speed") == 0) return ForecastMeasurement::WindSpeed;
    if (strcmp(name, "wind_direction") == 0) return ForecastMeasurement::WindDirection;
    if (strcmp(name, "rain") == 0) return ForecastMeasurement::Rain;
    if (strcmp(name, "co2") == 0) return ForecastMeasurement::CO2;
    if (strcmp(name, "pm25") == 0) return ForecastMeasurement::PM25;
    if (strcmp(name, "pm10") == 0) return ForecastMeasurement::PM10;
    return ForecastMeasurement::Count;
  }
};

inline ForecastMeasurement IForecast::toMeasurement(const char* name) {
  return parseMeasurement(name);
}

inline const char* IForecast::toString(ForecastMeasurement m) {
  switch (m) {
    case ForecastMeasurement::Temperature: return "temperature";
    case ForecastMeasurement::Humidity: return "humidity";
    case ForecastMeasurement::Pressure: return "pressure";
    case ForecastMeasurement::WindSpeed: return "wind_speed";
    case ForecastMeasurement::WindDirection: return "wind_direction";
    case ForecastMeasurement::Rain: return "rain";
    case ForecastMeasurement::CO2: return "co2";
    case ForecastMeasurement::PM25: return "pm25";
    case ForecastMeasurement::PM10: return "pm10";
    default: return "unknown";
  }
}

}  // namespace base