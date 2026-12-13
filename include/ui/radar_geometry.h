#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace ui::geometry {

struct Offset {
  float east, north;
  float distance() const { return sqrtf(east * east + north * north); }
};

struct Projection {
  double lat, lon;
  float longitudeScale;

  Projection(double latitude, double longitude)
      : lat(latitude), lon(longitude),
        longitudeScale(cosf(float(latitude) * (3.14159265f / 180.0f))) {}

  Offset project(float latitude, float longitude) const {
    // Both longitudes are in [-180, 180]. Use the nearest copy of the map.
    double delta = longitude - lon;
    if (delta > 180) delta -= 360;
    if (delta < -180) delta += 360;
    return {float(delta) * 111.f * longitudeScale, float(latitude - lat) * 111.f};
  }
};

// Cache both hits and misses. Several runways can share one airport.
template <size_t Count>
class AirportFilter {
  enum State : uint8_t { Unknown, Outside, Inside };
  State states[Count] = {};
  Projection center{0, 0};
  float radius = -1;

 public:
  void begin(double lat, double lon, float km) {
    if (center.lat == lat && center.lon == lon && radius == km) return;
    center = Projection(lat, lon);
    radius = km;
    std::fill_n(states, Count, Unknown);
  }

  template <typename Airport>
  bool contains(size_t index, const Airport& airport) {
    if (states[index] == Unknown) {
      const auto offset = center.project(airport.lat_e7 * 1e-7f, airport.lon_e7 * 1e-7f);
      states[index] = offset.distance() <= radius ? Inside : Outside;
    }
    return states[index] == Inside;
  }
};

// Intersect the segment's parameter interval with the disc in pixel space.
// Use double before multiplication to avoid overflowing integer products.
inline bool clipRunway(int cx, int cy, int radius, int& x0, int& y0, int& x1,
                       int& y1) {
  const double x = double(x0) - cx, y = double(y0) - cy;
  const double dx = double(x1) - x0, dy = double(y1) - y0;
  const double a = dx * dx + dy * dy;
  const double c = x * x + y * y - double(radius) * radius;
  if (a == 0) return c <= 0;
  const double b = x * dx + y * dy;
  const double disc = b * b - a * c;
  if (disc < 0) return false;
  const double root = std::sqrt(disc);
  const double start = std::max(0.0, (-b - root) / a);
  const double end = std::min(1.0, (-b + root) / a);
  if (start > end) return false;
  x1 = x0 + std::lround(dx * end);
  y1 = y0 + std::lround(dy * end);
  x0 += std::lround(dx * start);
  y0 += std::lround(dy * start);
  return true;
}

}  // namespace ui::geometry
