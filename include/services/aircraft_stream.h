#pragma once
#include <ArduinoJson.h>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

namespace services::adsb {
// Limit live allocations even if a selected string or nested record is huge.
class RecordMemory final : public ArduinoJson::Allocator {
  struct alignas(std::max_align_t) Header {
    size_t size;
  };
  size_t used = 0;

public:
  static constexpr size_t limit = 12288;
  void *allocate(size_t n) override { return reallocate(nullptr, n); }
  void deallocate(void *p) override {
    if (!p)
      return;
    auto *h = static_cast<Header *>(p) - 1;
    used -= h->size;
    std::free(h);
  }
  void *reallocate(void *p, size_t n) override {
    if (!n) {
      deallocate(p);
      return nullptr;
    }
    auto *h = p ? static_cast<Header *>(p) - 1 : nullptr;
    const size_t base = used - (h ? h->size : 0);
    if (base > limit - sizeof(Header) || n > limit - base - sizeof(Header))
      return nullptr;
    h = static_cast<Header *>(std::realloc(h, n + sizeof(Header)));
    if (!h)
      return nullptr;
    h->size = n + sizeof(Header);
    used = base + h->size;
    return h + 1;
  }
};

// ArduinoJson stops after a closing quote, brace or bracket. For top-level
// numbers it looks ahead one byte, so keep their delimiter in this cursor.
template <class Body> struct Cursor {
  Body &body;
  int next = -2;
  bool scalar = false;
  int peek() {
    if (next == -2)
      next = body.read();
    return next;
  }
  int read() {
    const int c = peek();
    if (scalar && (c == ',' || c == '}' || space(c)))
      return -1;
    next = -2;
    return c;
  }
  static bool space(int c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
  }
  int token() {
    while (space(peek()))
      read();
    return peek();
  }
  bool take(int c) {
    if (token() != c)
      return false;
    read();
    return true;
  }
};

template <class Body, class Visit>
bool streamAircraft(Body &body, const JsonDocument &filter, double &stamp,
                    Visit visit) {
  Cursor<Body> in{body};
  RecordMemory memory;
  JsonDocument value(&memory);
  bool haveTime = false, haveList = false;
  if (!in.take('{'))
    return false;
  do {
    if (in.token() != '"' || deserializeJson(value, in) || !in.take(':'))
      return false;
    const JsonString key = value.as<JsonString>();
    const bool time = key == "now";
    const bool list = key == "aircraft";
    if (list) {
      if (haveList || !in.take('['))
        return false;
      haveList = true;
      if (in.take(']'))
        continue;
      do {
        if (in.token() != '{' ||
            deserializeJson(value, in, DeserializationOption::Filter(filter)))
          return false;
        visit(value.as<JsonObject>());
      } while (in.take(','));
      if (!in.take(']'))
        return false;
    } else {
      const int c = in.token();
      in.scalar = c != '"' && c != '[' && c != '{';
      if (time) {
        if (deserializeJson(value, in))
          return false;
      } else if (deserializeJson(
                     value, in,
                     DeserializationOption::Filter(JsonVariantConst{}))) {
        return false;
      }
      in.scalar = false;
      if (time) {
        if (haveTime || !value.is<double>())
          return false;
        stamp = value.as<double>();
        if (!std::isfinite(stamp) || stamp <= 0)
          return false;
        haveTime = true;
      }
    }
  } while (in.take(','));
  return haveList && haveTime && in.take('}') && in.token() < 0;
}
} // namespace services::adsb
