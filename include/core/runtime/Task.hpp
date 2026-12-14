#pragma once

#include <cstdint>

// =============================================================================
// ESP32-Base — Task Abstraction (Runtime Manager seed)
// =============================================================================
// D-0012 / D-0039 / D-0052 / D-0053. Hides FreeRTOS behind an interface
// to avoid coupling to its API. Affinity defaults to AUTO (xTaskCreate, tskNO_AFFINITY);
// pinning only used with justification.

namespace base {

using TaskFunction = void (*)(void*);

class Task {
public:
  Task(TaskFunction fn, const char* name, uint32_t stackBytes, uint32_t priority, void* arg = nullptr);
  ~Task();

  Task(const Task&) = delete;
  Task& operator=(const Task&) = delete;

  bool start();
  void stop();
  bool running() const { return handle_ != nullptr; }

private:
  TaskFunction fn_;
  const char* name_;
  uint32_t stack_;
  uint32_t priority_;
  void* arg_;
  void* handle_ = nullptr;
};

}  // namespace base
