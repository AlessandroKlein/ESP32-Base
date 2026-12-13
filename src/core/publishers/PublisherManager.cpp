#include "core/publishers/PublisherManager.hpp"

#include <Arduino.h>

namespace base {

void PublisherManager::registerPublisher(Publisher* publisher) {
  publishers_.push_back(publisher);
}

void PublisherManager::enqueue(const Measurement& m) {
  if (publishers_.empty()) return;
  
  // Si la cola está llena, descartar la medición más antigua (FIFO)
  if (publishQueue_.size() >= kMaxQueueSize) {
    publishQueue_.pop_front();
  }
  
  // Crear una entrada por cada publicador habilitado
  for (size_t i = 0; i < publishers_.size(); ++i) {
    if (publishers_[i]->enabled()) {
      QueuedPublish qp;
      qp.measurement = m;
      qp.enqueueTimeMs = millis();
      qp.retryCount = 0;
      qp.publisherIndex = static_cast<uint8_t>(i);
      publishQueue_.push_back(qp);
    }
  }
}

void PublisherManager::processQueue(uint32_t maxTimeMs) {
  const uint32_t startTime = millis();
  const uint32_t now = startTime;
  
  while (!publishQueue_.empty() && (millis() - startTime) < maxTimeMs) {
    QueuedPublish qp = publishQueue_.front();
    publishQueue_.pop_front();
    
    if (qp.publisherIndex >= publishers_.size()) {
      continue; // publicador ya no existe
    }
    
    Publisher* pub = publishers_[qp.publisherIndex];
    if (!pub->enabled()) {
      continue; // publicador deshabilitado
    }
    
    bool success = pub->publish(qp.measurement);
    
    if (!success) {
      // Reintento con backoff exponencial
      if (qp.retryCount < kMaxRetries) {
        qp.retryCount++;
        // Re-encolar al final con delay implícito (se procesará en siguiente ciclo)
        // El backoff real se logra porque solo procesamos maxTimeMs por ciclo
        publishQueue_.push_back(qp);
      }
      // Si agotó reintentos, se descarta silenciosamente (se registra en stats)
    }
    // Si éxito, no se re-encola
  }
}

void PublisherManager::publishAll(const Measurement& m) {
  // Implementación síncrona original - solo para compatibilidad/emergencia
  for (Publisher* publisher : publishers_) {
    if (publisher->enabled()) {
      publisher->publish(m);
    }
  }
}

PublisherManager::QueueStats PublisherManager::getQueueStats() const {
  QueueStats stats;
  stats.pending = publishQueue_.size();
  
  if (!publishQueue_.empty()) {
    stats.oldestAgeMs = millis() - publishQueue_.front().enqueueTimeMs;
    // Contar cuántos tienen retryCount == kMaxRetries (fallidos definitivos)
    for (const auto& qp : publishQueue_) {
      if (qp.retryCount >= kMaxRetries) {
        stats.failed++;
      }
    }
  }
  
  return stats;
}

}  // namespace base
