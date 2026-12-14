#pragma once

#include <Arduino.h>
#include <cstdint>
#include <deque>

#include "core/Measurement.hpp"

// =============================================================================
// ESP32-Base — Almacén de histórico (backend LittleFS)
// =============================================================================
// D-0046 / D-0057. Registro JSONL de mediciones sobre LittleFS. La retención por
// niveles (alta resolución + agregados) se añadirá en una iteración posterior.

namespace base {

class HistoryStore {
public:
  bool begin(const char* path = "/history.jsonl");
  // Activa el almacenamiento en microSD (SPI). Si no se activa (o falla), no se
  // guarda histórico: las gráficas quedan vacías para no gastar memoria interna.
  bool enableSd(uint8_t csPin);
  bool sdEnabled() const { return sdEnabled_; }

  bool append(const Measurement& m);
  bool readRecent(std::deque<Measurement>& out, size_t maxCount);
  // Agregación por niveles: baja la resolución de lo más viejo que `cutoffEpoch`
  // a promedios por bucket (segundos) y lo deja en el archivo de agregados.
  bool aggregate(uint32_t bucketSeconds, uint32_t cutoffEpoch);
  bool readAggregated(std::deque<Measurement>& out, size_t maxCount);

  size_t count() const { return count_; }
  uint32_t maxEntries() const { return maxEntries_; }
  void setMaxEntries(uint32_t max) { maxEntries_ = max; }

  // Retención por tiempo (segundos); 0 = deshabilitada.
  void setRetentionSeconds(uint32_t s) { retentionSeconds_ = s; }
  bool prune(uint32_t nowEpoch);  // descarta lo más antiguo que el umbral
  String status() const { return sdEnabled_ ? "ok" : "sd_absent"; }
  
  // Backend de almacenamiento
  enum class Backend { LittleFS, Flash, SD };
  void setBackend(Backend b) { backend_ = b; }
  Backend backend() const { return backend_; }
  bool hasStorage() const { return backend_ == Backend::SD ? sdEnabled_ : true; }

private:
  bool rotate();
  void countEntries();

  String path_;
  String aggPath_;
  size_t count_ = 0;
  uint32_t maxEntries_ = 10000;
  uint32_t retentionSeconds_ = 0;
  bool sdEnabled_ = false;
  Backend backend_ = Backend::LittleFS;
};

}  // namespace base
