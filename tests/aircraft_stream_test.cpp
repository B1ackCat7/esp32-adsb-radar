#include "services/aircraft_stream.h"
#include "services/diagnostics.h"
#include "services/http_body_framing.h"
#include <cassert>
#include <string>

struct Source {
  std::string text;
  size_t pos = 0;
  int read() { return pos < text.size() ? text[pos++] : -1; }
};
int main() {
  using namespace services;
  JsonDocument filter;
  filter["hex"] = true;
  auto test = [&](std::string text, unsigned expected, int extra = 0) {
    Source src{text};
    http::BodyFramer<Source> body(src, http::BodyFraming::kIdentity,
                                  text.size() + extra);
    double time = 0;
    unsigned count = 0;
    bool ok = adsb::streamAircraft(body, filter, time, [&](JsonObject obj) {
      assert(obj["hex"] == "abc" && obj.size() == 1);
      ++count;
    });
    return ok && !body.truncated() && time == 1.5 && count == expected;
  };
  std::string list;
  for (int i = 0; i < 512; ++i) {
    if (i)
      list += ',';
    list += R"({"hex":"abc","ignored":[{"x":"}],\""}]})";
  }
  assert(
      test(R"({"aircraft":[)" + list + R"(],"messages":123,"now":1.5})", 512));
  std::string empty = R"({"now":1.5, "other":{"data":[1,2]}, "aircraft":[]})";
  assert(test(empty, 0));
  assert(test(R"({"padding":")" + std::string(48000, 'x') +
                  R"(","now":1.5,"aircraft":[]})",
              0));
  assert(!test(empty, 0, 1));
  assert(!test(empty + "x", 0));
  assert(!test(R"({"now":1.5,"aircraft":[{"hex":"abc"},]})", 1));
  assert(!test(R"({"now":1.5,"aircraft":[],"now":1.5})", 0));
  assert(!test(R"({"now":1.5,"aircraft":[{"hex":")" + std::string(30000, 'x') +
                   R"("}]})",
               0));
  for (size_t i = 0; i < empty.size(); ++i)
    assert(!test(empty.substr(0, i), 0));
  ReconnectSchedule r;
  assert(!r.poll(false, 0xfffffff0, 4, 15));
  assert(r.poll(false, 0xfffffff4, 4, 15));
  assert(!r.poll(false, 2, 4, 15));
  assert(r.poll(false, 3, 4, 15));
  assert(!r.poll(true, 4, 4, 15));
  assert(!r.poll(false, 50, 4, 15));
}
