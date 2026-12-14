#pragma once

#include <vector>
#include <queue>
#include <deque>

#include "core/Measurement.hpp"
#include "core/publishers/Publisher.hpp"

// =============================================================================
// ESP32-Base — Registro de publicadores con cola Store & Forward
// =============================================================================
// D-0010 + Store & Forward: evita bloquear el loop principal (TWDT 10 s).
// Las publicaciones se encolan y se procesan de forma asíncrona en chunks
// pequeños desde loop().

namespace base {

struct QueuedPublish {
  Measurement measurement;
  uint32_t enqueueTimeMs;
  uint8_t retryCount = 0;
  uint8_t publisherIndex = 0;  // índice del publicador en publishers_
};

class PublisherManager {
public:
  void registerPublisher(Publisher* publisher);
  
  // Encolar para publicación asíncrona (no bloqueante)
  void enqueue(const Measurement& m);
  
  // Procesar la cola en chunks (llamar desde loop() periódicamente)
  void processQueue(uint32_t maxTimeMs = 500);
  
  // Publicación síncrona inmediata (solo para compatibilidad/emergencia)
  void publishAll(const Measurement& m);
  
  size_t count() const { return publishers_.size(); }
  size_t queueSize() const { return publishQueue_.size(); }
  bool queueEmpty() const { return publishQueue_.empty(); }
  
  // Estadísticas de la cola
  struct QueueStats {
    size_t pending = 0;
    size_t failed = 0;
    uint32_t oldestAgeMs = 0;
  };
  QueueStats getQueueStats() const;

private:
  std::vector<Publisher*> publishers_;
  std::deque<QueuedPublish> publishQueue_;
  static constexpr size_t kMaxQueueSize = 500;
  static constexpr uint8_t kMaxRetries = 3;
};

}  // namespace base
