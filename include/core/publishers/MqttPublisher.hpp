#pragma once

#include <Arduino.h>

#include "core/publishers/Publisher.hpp"

// =============================================================================
// ESP32-Base — Publicador MQTT
// =============================================================================
// D-0010 / README §56. Publica el Modelo Canónico como JSON en un topic.
// Queda deshabilitado si el host está vacío.

namespace base {

class MqttPublisher : public Publisher {
public:
  MqttPublisher(const char* id, const char* host, uint16_t port, const char* topic);

  void configure(const char* host, uint16_t port, const char* topic,
                 const char* user, const char* pass);

  const char* id() const override;
  bool enabled() const override;
  bool publish(const Measurement& m) override;

private:
  const char* id_;
  String host_;
  uint16_t port_;
  String topic_;
  String user_;
  String pass_;
};

}  // namespace base
