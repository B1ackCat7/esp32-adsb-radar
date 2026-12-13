#include "ui/radar_geometry.h"

#include <cassert>

using namespace ui::geometry;

int main() {
  const Projection east(0, 179.9), west(0, -179.9);
  assert(std::abs(east.project(0, -179.9f).east - 22.2f) < 0.002f);
  assert(std::abs(west.project(0, 179.9f).east + 22.2f) < 0.002f);
  assert(Projection(0, -180).project(0, 180).distance() == 0);
  const auto p = Projection(60, 10).project(61, 11);
  assert(std::abs(p.east - 55.5f) < 0.001f && p.north == 111);

  struct Airport { int32_t lat_e7, lon_e7; };
  const Airport a{0, -1799000000}, b{0, 1795000000};
  AirportFilter<2> filter;
  filter.begin(0, 179.9, 35);
  assert(filter.contains(0, a) && !filter.contains(1, b));
  filter.begin(0, 179.9, 70);
  assert(filter.contains(0, a) && filter.contains(1, b));
  filter.begin(0, 179.3, 70);
  assert(!filter.contains(0, a) && filter.contains(1, b));
  filter.begin(2, 179.3, 70);
  assert(!filter.contains(1, b));

  int x = -100000, y = 120, u = 100000, v = 120;
  assert(clipRunway(120, 120, 107, x, y, u, v));
  assert(x == 13 && u == 227 && y == 120 && v == 120);
  x = 130; u = 110; y = v = 13;
  assert(clipRunway(120, 120, 107, x, y, u, v));
  assert(x == 120 && u == 120);
  assert(clipRunway(120, 120, 107, x, y, u, v));
  y = v = 12;
  assert(!clipRunway(120, 120, 107, x, y, u, v));
  x = 100; u = 140;
  assert(!clipRunway(120, 120, 107, x, y, u, v));
  y = v = 120; u = 230;
  assert(clipRunway(120, 120, 107, x, y, u, v));
  assert(x == 100 && u == 227);
}
