#pragma once
#include <Library/core/common_setting.hpp>

namespace point3d_detail {

inline bool fits_ll(i128 value) {
  return numeric_limits<ll>::min() <= value && value <= numeric_limits<ll>::max();
}

// 引数は ll の座標または2座標の差．
inline i128 abs_wide(i128 value) {
  return value < 0 ? -value : value;
}

inline bool squared_length(i128 x, i128 y, i128 z, ll& result) {
  const auto ax = static_cast<__uint128_t>(abs_wide(x));
  const auto ay = static_cast<__uint128_t>(abs_wide(y));
  const auto az = static_cast<__uint128_t>(abs_wide(z));
  // 各成分の2乗は符号なし128ビットに収まる．非負なので部分和も ll で検査できる．
  ll xy;
  return !__builtin_add_overflow(ax * ax, ay * ay, &xy) &&
         !__builtin_add_overflow(xy, az * az, &result);
}

inline ull mix(ull value) noexcept {
  value += 0x9e3779b97f4a7c15ULL;
  value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
  value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
  return value ^ (value >> 31);
}

} // namespace point3d_detail

struct Point3D {
  ll x = 0, y = 0, z = 0;

  Point3D() = default;
  Point3D(ll x_, ll y_, ll z_) : x(x_), y(y_), z(z_) {}

  Point3D operator+(const Point3D& p) const {
    const i128 nx = i128(x) + p.x, ny = i128(y) + p.y, nz = i128(z) + p.z;
    assert(point3d_detail::fits_ll(nx) && "Point3D::operator+: x overflow");
    assert(point3d_detail::fits_ll(ny) && "Point3D::operator+: y overflow");
    assert(point3d_detail::fits_ll(nz) && "Point3D::operator+: z overflow");
    return {ll(nx), ll(ny), ll(nz)};
  }

  Point3D operator-(const Point3D& p) const {
    const i128 nx = i128(x) - p.x, ny = i128(y) - p.y, nz = i128(z) - p.z;
    assert(point3d_detail::fits_ll(nx) && "Point3D::operator-: x overflow");
    assert(point3d_detail::fits_ll(ny) && "Point3D::operator-: y overflow");
    assert(point3d_detail::fits_ll(nz) && "Point3D::operator-: z overflow");
    return {ll(nx), ll(ny), ll(nz)};
  }

  Point3D operator-() const {
    const i128 nx = -i128(x), ny = -i128(y), nz = -i128(z);
    assert(point3d_detail::fits_ll(nx) && "Point3D::operator- (unary): x overflow");
    assert(point3d_detail::fits_ll(ny) && "Point3D::operator- (unary): y overflow");
    assert(point3d_detail::fits_ll(nz) && "Point3D::operator- (unary): z overflow");
    return {ll(nx), ll(ny), ll(nz)};
  }

  Point3D& operator+=(const Point3D& p) {
    const i128 nx = i128(x) + p.x, ny = i128(y) + p.y, nz = i128(z) + p.z;
    assert(point3d_detail::fits_ll(nx) && "Point3D::operator+=: x overflow");
    assert(point3d_detail::fits_ll(ny) && "Point3D::operator+=: y overflow");
    assert(point3d_detail::fits_ll(nz) && "Point3D::operator+=: z overflow");
    *this = {ll(nx), ll(ny), ll(nz)};
    return *this;
  }

  Point3D& operator-=(const Point3D& p) {
    const i128 nx = i128(x) - p.x, ny = i128(y) - p.y, nz = i128(z) - p.z;
    assert(point3d_detail::fits_ll(nx) && "Point3D::operator-=: x overflow");
    assert(point3d_detail::fits_ll(ny) && "Point3D::operator-=: y overflow");
    assert(point3d_detail::fits_ll(nz) && "Point3D::operator-=: z overflow");
    *this = {ll(nx), ll(ny), ll(nz)};
    return *this;
  }

  Point3D operator*(ll k) const {
    const i128 nx = i128(x) * k, ny = i128(y) * k, nz = i128(z) * k;
    assert(point3d_detail::fits_ll(nx) && "Point3D::operator*: x overflow");
    assert(point3d_detail::fits_ll(ny) && "Point3D::operator*: y overflow");
    assert(point3d_detail::fits_ll(nz) && "Point3D::operator*: z overflow");
    return {ll(nx), ll(ny), ll(nz)};
  }

  Point3D& operator*=(ll k) {
    const i128 nx = i128(x) * k, ny = i128(y) * k, nz = i128(z) * k;
    assert(point3d_detail::fits_ll(nx) && "Point3D::operator*=: x overflow");
    assert(point3d_detail::fits_ll(ny) && "Point3D::operator*=: y overflow");
    assert(point3d_detail::fits_ll(nz) && "Point3D::operator*=: z overflow");
    *this = {ll(nx), ll(ny), ll(nz)};
    return *this;
  }

  auto operator<=>(const Point3D&) const = default;

  tuple<ll,ll,ll> debug_view() const {
    return {x,y,z};
  }
};

using point3d=Point3D;
using p3d=Point3D;

inline Point3D operator*(ll k, const Point3D& p) {
  return p * k;
}

inline istream& operator>>(istream& is, Point3D& p) {
  return is >> p.x >> p.y >> p.z;
}

inline ostream& operator<<(ostream& os, const Point3D& p) {
  return os << p.x << ' ' << p.y << ' ' << p.z;
}

inline ll dot(const Point3D& p, const Point3D& q) {
  __uint128_t positive = 0, negative = 0;
  // 3項の絶対値の総和は高々 3 * 2^126．正負の累積値は符号なし128ビットに収まる．
  for (const i128 term : {i128(p.x) * q.x, i128(p.y) * q.y, i128(p.z) * q.z}) {
    if (term < 0) negative += static_cast<__uint128_t>(-term);
    else positive += static_cast<__uint128_t>(term);
  }
  ll result;
  [[maybe_unused]] const bool overflow = __builtin_sub_overflow(positive, negative, &result);
  assert(!overflow && "Point3D::dot: result overflow");
  return result;
}

inline Point3D cross(const Point3D& p, const Point3D& q) {
  // ll 同士の積は [-2^126 + 2^63, 2^126] にあり，2つの積の差は i128 に収まる．
  const i128 x = i128(p.y) * q.z - i128(p.z) * q.y;
  const i128 y = i128(p.z) * q.x - i128(p.x) * q.z;
  const i128 z = i128(p.x) * q.y - i128(p.y) * q.x;
  assert(point3d_detail::fits_ll(x) && "Point3D::cross: x overflow");
  assert(point3d_detail::fits_ll(y) && "Point3D::cross: y overflow");
  assert(point3d_detail::fits_ll(z) && "Point3D::cross: z overflow");
  return {ll(x), ll(y), ll(z)};
}

inline ll norm_l1(const Point3D& p) {
  using point3d_detail::abs_wide;
  const i128 result = abs_wide(p.x) + abs_wide(p.y) + abs_wide(p.z);
  assert(point3d_detail::fits_ll(result) && "Point3D::norm_l1: result overflow");
  return ll(result);
}

inline ll norm_l2_sq(const Point3D& p) {
  ll result = 0;
  [[maybe_unused]] const bool fits = point3d_detail::squared_length(p.x, p.y, p.z, result);
  assert(fits && "Point3D::norm_l2_sq: result overflow");
  return result;
}

inline ll norm_linf(const Point3D& p) {
  using point3d_detail::abs_wide;
  const i128 result = max({abs_wide(p.x), abs_wide(p.y), abs_wide(p.z)});
  assert(point3d_detail::fits_ll(result) && "Point3D::norm_linf: result overflow");
  return ll(result);
}

inline ll dist_l1(const Point3D& p, const Point3D& q) {
  using point3d_detail::abs_wide;
  const i128 dx = i128(p.x) - q.x, dy = i128(p.y) - q.y, dz = i128(p.z) - q.z;
  const i128 result = abs_wide(dx) + abs_wide(dy) + abs_wide(dz);
  assert(point3d_detail::fits_ll(result) && "Point3D::dist_l1: result overflow");
  return ll(result);
}

inline ll dist_l2_sq(const Point3D& p, const Point3D& q) {
  const i128 dx = i128(p.x) - q.x, dy = i128(p.y) - q.y, dz = i128(p.z) - q.z;
  ll result = 0;
  [[maybe_unused]] const bool fits = point3d_detail::squared_length(dx, dy, dz, result);
  assert(fits && "Point3D::dist_l2_sq: result overflow");
  return result;
}

inline ll dist_linf(const Point3D& p, const Point3D& q) {
  using point3d_detail::abs_wide;
  const i128 dx = i128(p.x) - q.x, dy = i128(p.y) - q.y, dz = i128(p.z) - q.z;
  const i128 result = max({abs_wide(dx), abs_wide(dy), abs_wide(dz)});
  assert(point3d_detail::fits_ll(result) && "Point3D::dist_linf: result overflow");
  return ll(result);
}

inline Point3D rot90_x(const Point3D& p, ll k = 1) {
  i128 y, z;
  switch ((k % 4 + 4) % 4) {
    case 1: y = -i128(p.z); z = p.y; break;
    case 2: y = -i128(p.y); z = -i128(p.z); break;
    case 3: y = p.z; z = -i128(p.y); break;
    default: return p;
  }
  assert(point3d_detail::fits_ll(y) && "Point3D::rot90_x: y overflow");
  assert(point3d_detail::fits_ll(z) && "Point3D::rot90_x: z overflow");
  return {p.x, ll(y), ll(z)};
}

inline Point3D rot90_y(const Point3D& p, ll k = 1) {
  i128 x, z;
  switch ((k % 4 + 4) % 4) {
    case 1: x = p.z; z = -i128(p.x); break;
    case 2: x = -i128(p.x); z = -i128(p.z); break;
    case 3: x = -i128(p.z); z = p.x; break;
    default: return p;
  }
  assert(point3d_detail::fits_ll(x) && "Point3D::rot90_y: x overflow");
  assert(point3d_detail::fits_ll(z) && "Point3D::rot90_y: z overflow");
  return {ll(x), p.y, ll(z)};
}

inline Point3D rot90_z(const Point3D& p, ll k = 1) {
  i128 x, y;
  switch ((k % 4 + 4) % 4) {
    case 1: x = -i128(p.y); y = p.x; break;
    case 2: x = -i128(p.x); y = -i128(p.y); break;
    case 3: x = p.y; y = -i128(p.x); break;
    default: return p;
  }
  assert(point3d_detail::fits_ll(x) && "Point3D::rot90_z: x overflow");
  assert(point3d_detail::fits_ll(y) && "Point3D::rot90_z: y overflow");
  return {ll(x), ll(y), p.z};
}

inline Point3D rot45_x(const Point3D& p) {
  const i128 y = i128(p.y) - p.z, z = i128(p.y) + p.z;
  assert(point3d_detail::fits_ll(y) && "Point3D::rot45_x: y overflow");
  assert(point3d_detail::fits_ll(z) && "Point3D::rot45_x: z overflow");
  return {p.x, ll(y), ll(z)};
}

inline Point3D rot45_y(const Point3D& p) {
  const i128 x = i128(p.x) + p.z, z = i128(p.z) - p.x;
  assert(point3d_detail::fits_ll(x) && "Point3D::rot45_y: x overflow");
  assert(point3d_detail::fits_ll(z) && "Point3D::rot45_y: z overflow");
  return {ll(x), p.y, ll(z)};
}

inline Point3D rot45_z(const Point3D& p) {
  const i128 x = i128(p.x) - p.y, y = i128(p.x) + p.y;
  assert(point3d_detail::fits_ll(x) && "Point3D::rot45_z: x overflow");
  assert(point3d_detail::fits_ll(y) && "Point3D::rot45_z: y overflow");
  return {ll(x), ll(y), p.z};
}

inline size_t hash_value(const Point3D& p) noexcept {
  using point3d_detail::mix;
  return static_cast<size_t>(mix(mix(mix(ull(p.x)) ^ ull(p.y)) ^ ull(p.z)));
}

template<>
struct std::hash<Point3D> {
  size_t operator()(const Point3D& p) const noexcept {
    return hash_value(p);
  }
};
