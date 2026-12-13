#pragma once
#include <cstdint>

namespace services {
struct Diagnostics {
  uint32_t drawUs = 0, networkMs = 0, reconnects = 0;
  uint32_t aircraftOk = 0, aircraftErrors = 0, bytes = 0;
  const char *result = "Waiting";
};
inline Diagnostics diagnostics;

struct ReconnectSchedule {
  bool down = false;
  uint32_t since = 0, wait = 0;
  bool poll(bool connected, uint32_t now, uint32_t grace, uint32_t interval) {
    if (connected) {
      down = false;
      return false;
    }
    if (!down) {
      down = true;
      since = now;
      wait = grace;
      return false;
    }
    if (uint32_t(now - since) < wait)
      return false;
    since = now;
    wait = interval;
    return true;
  }
};
} // namespace services
