#pragma once
#include <Library/core/common_setting.hpp>

namespace point2d_detail {

inline bool fits_ll(i128 value) {
  return numeric_limits<ll>::min() <= value && value <= numeric_limits<ll>::max();
}

// 引数は ll の座標または2座標の差．
inline i128 abs_wide(i128 value) {
  return value < 0 ? -value : value;
}

inline bool squared_length(i128 x, i128 y, ll& result) {
  const auto ax = static_cast<__uint128_t>(abs_wide(x));
  const auto ay = static_cast<__uint128_t>(abs_wide(y));
  // 各成分の2乗は128ビットに収まる．和は ll に収まるか直接判定する．
  return !__builtin_add_overflow(ax * ax, ay * ay, &result);
}

inline int product_sign(i128 a, i128 b) {
  if (a == 0 || b == 0) return 0;
  return (a < 0) == (b < 0) ? 1 : -1;
}

inline ull mix(ull value) noexcept {
  value += 0x9e3779b97f4a7c15ULL;
  value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
  value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
  return value ^ (value >> 31);
}

} // namespace point2d_detail

struct Point2D {
  ll x = 0, y = 0;

  Point2D() = default;
  Point2D(ll x_, ll y_) : x(x_), y(y_) {}

  Point2D operator+(const Point2D& p) const {
    const i128 nx = i128(x) + p.x, ny = i128(y) + p.y;
    assert(point2d_detail::fits_ll(nx) && "Point2D::operator+: x overflow");
    assert(point2d_detail::fits_ll(ny) && "Point2D::operator+: y overflow");
    return {ll(nx), ll(ny)};
  }

  Point2D operator-(const Point2D& p) const {
    const i128 nx = i128(x) - p.x, ny = i128(y) - p.y;
    assert(point2d_detail::fits_ll(nx) && "Point2D::operator-: x overflow");
    assert(point2d_detail::fits_ll(ny) && "Point2D::operator-: y overflow");
    return {ll(nx), ll(ny)};
  }

  Point2D operator-() const {
    const i128 nx = -i128(x), ny = -i128(y);
    assert(point2d_detail::fits_ll(nx) && "Point2D::operator- (unary): x overflow");
    assert(point2d_detail::fits_ll(ny) && "Point2D::operator- (unary): y overflow");
    return {ll(nx), ll(ny)};
  }

  Point2D& operator+=(const Point2D& p) {
    const i128 nx = i128(x) + p.x, ny = i128(y) + p.y;
    assert(point2d_detail::fits_ll(nx) && "Point2D::operator+=: x overflow");
    assert(point2d_detail::fits_ll(ny) && "Point2D::operator+=: y overflow");
    x = ll(nx);
    y = ll(ny);
    return *this;
  }

  Point2D& operator-=(const Point2D& p) {
    const i128 nx = i128(x) - p.x, ny = i128(y) - p.y;
    assert(point2d_detail::fits_ll(nx) && "Point2D::operator-=: x overflow");
    assert(point2d_detail::fits_ll(ny) && "Point2D::operator-=: y overflow");
    x = ll(nx);
    y = ll(ny);
    return *this;
  }

  Point2D operator*(ll k) const {
    const i128 nx = i128(x) * k, ny = i128(y) * k;
    assert(point2d_detail::fits_ll(nx) && "Point2D::operator*: x overflow");
    assert(point2d_detail::fits_ll(ny) && "Point2D::operator*: y overflow");
    return {ll(nx), ll(ny)};
  }

  Point2D& operator*=(ll k) {
    const i128 nx = i128(x) * k, ny = i128(y) * k;
    assert(point2d_detail::fits_ll(nx) && "Point2D::operator*=: x overflow");
    assert(point2d_detail::fits_ll(ny) && "Point2D::operator*=: y overflow");
    x = ll(nx);
    y = ll(ny);
    return *this;
  }

  auto operator<=>(const Point2D&) const = default;

  pair<ll,ll> debug_view() const {
    return {x,y};
  }
};

using point2d=Point2D;
using p2d=Point2D;

inline Point2D operator*(ll k, const Point2D& p) {
  return p * k;
}

inline istream& operator>>(istream& is, Point2D& p) {
  return is >> p.x >> p.y;
}

inline ostream& operator<<(ostream& os, const Point2D& p) {
  return os << p.x << ' ' << p.y;
}

namespace point2d_detail {

// ll 同士の積の範囲は [-2^126 + 2^63, 2^126]．2つの積の差は i128 に収まる．
inline i128 cross_wide(const Point2D& p, const Point2D& q) {
  return i128(p.x) * q.y - i128(p.y) * q.x;
}

} // namespace point2d_detail

inline ll dot(const Point2D& p, const Point2D& q) {
  ll result;
  [[maybe_unused]] const bool overflow =
    __builtin_add_overflow(i128(p.x) * q.x, i128(p.y) * q.y, &result);
  assert(!overflow && "Point2D::dot: result overflow");
  return result;
}

inline ll cross(const Point2D& p, const Point2D& q) {
  const i128 result = point2d_detail::cross_wide(p, q);
  assert(point2d_detail::fits_ll(result) && "Point2D::cross: result overflow");
  return ll(result);
}

inline ll norm_l1(const Point2D& p) {
  const i128 result = point2d_detail::abs_wide(p.x) + point2d_detail::abs_wide(p.y);
  assert(point2d_detail::fits_ll(result) && "Point2D::norm_l1: result overflow");
  return ll(result);
}

inline ll norm_l2_sq(const Point2D& p) {
  ll result;
  [[maybe_unused]] const bool fits = point2d_detail::squared_length(p.x, p.y, result);
  assert(fits && "Point2D::norm_l2_sq: result overflow");
  return result;
}

inline ll norm_linf(const Point2D& p) {
  const i128 result = max(point2d_detail::abs_wide(p.x), point2d_detail::abs_wide(p.y));
  assert(point2d_detail::fits_ll(result) && "Point2D::norm_linf: result overflow");
  return ll(result);
}

inline ll dist_l1(const Point2D& p, const Point2D& q) {
  const i128 dx = i128(p.x) - q.x, dy = i128(p.y) - q.y;
  const i128 result = point2d_detail::abs_wide(dx) + point2d_detail::abs_wide(dy);
  assert(point2d_detail::fits_ll(result) && "Point2D::dist_l1: result overflow");
  return ll(result);
}

inline ll dist_l2_sq(const Point2D& p, const Point2D& q) {
  const i128 dx = i128(p.x) - q.x, dy = i128(p.y) - q.y;
  ll result;
  [[maybe_unused]] const bool fits = point2d_detail::squared_length(dx, dy, result);
  assert(fits && "Point2D::dist_l2_sq: result overflow");
  return result;
}

inline ll dist_linf(const Point2D& p, const Point2D& q) {
  const i128 dx = i128(p.x) - q.x, dy = i128(p.y) - q.y;
  const i128 result = max(point2d_detail::abs_wide(dx), point2d_detail::abs_wide(dy));
  assert(point2d_detail::fits_ll(result) && "Point2D::dist_linf: result overflow");
  return ll(result);
}

inline Point2D rot90(const Point2D& p, ll k = 1) {
  i128 nx, ny;
  switch ((k % 4 + 4) % 4) {
    case 1: nx = -i128(p.y); ny = p.x; break;
    case 2: nx = -i128(p.x); ny = -i128(p.y); break;
    case 3: nx = p.y; ny = -i128(p.x); break;
    default: return p;
  }
  assert(point2d_detail::fits_ll(nx) && "Point2D::rot90: x overflow");
  assert(point2d_detail::fits_ll(ny) && "Point2D::rot90: y overflow");
  return {ll(nx), ll(ny)};
}

inline Point2D rot45(const Point2D& p) {
  const i128 nx = i128(p.x) - p.y, ny = i128(p.x) + p.y;
  assert(point2d_detail::fits_ll(nx) && "Point2D::rot45: x overflow");
  assert(point2d_detail::fits_ll(ny) && "Point2D::rot45: y overflow");
  return {ll(nx), ll(ny)};
}

// a から b，c の順に進んで反時計回りに曲がる場合のみ true．
inline bool ccw(const Point2D& a, const Point2D& b, const Point2D& c) {
  using point2d_detail::abs_wide;
  using point2d_detail::product_sign;
  const i128 bx = i128(b.x) - a.x, by = i128(b.y) - a.y;
  const i128 cx = i128(c.x) - a.x, cy = i128(c.y) - a.y;
  const int lhs_sign = product_sign(bx, cy), rhs_sign = product_sign(by, cx);
  if (lhs_sign != rhs_sign) return lhs_sign > rhs_sign;
  if (lhs_sign == 0) return false;

  // 各積の絶対値は unsigned 128 ビットに収まる．差を作らず大小を比較する．
  const __uint128_t lhs = static_cast<__uint128_t>(abs_wide(bx)) * abs_wide(cy);
  const __uint128_t rhs = static_cast<__uint128_t>(abs_wide(by)) * abs_wide(cx);
  return lhs_sign > 0 ? lhs > rhs : lhs < rhs;
}

inline int half_plane(const Point2D& p) {
  return p.y > 0 || (p.y == 0 && p.x >= 0) ? 0 : 1;
}

inline bool arg_less(const Point2D& a, const Point2D& b) {
  const bool za = a.x == 0 && a.y == 0, zb = b.x == 0 && b.y == 0;
  if (za || zb) return za && !zb;

  const int ha = half_plane(a), hb = half_plane(b);
  if (ha != hb) return ha < hb;

  const i128 cr = point2d_detail::cross_wide(a, b);
  if (cr != 0) return cr > 0;

  // 同方向なら非零成分の絶対値だけで長さを比較できる．
  using point2d_detail::abs_wide;
  if (a.x != 0) return abs_wide(a.x) < abs_wide(b.x);
  return abs_wide(a.y) < abs_wide(b.y);
}

inline size_t hash_value(const Point2D& p) noexcept {
  using point2d_detail::mix;
  return static_cast<size_t>(mix(mix(ull(p.x)) ^ ull(p.y)));
}

template<>
struct std::hash<Point2D> {
  size_t operator()(const Point2D& p) const noexcept {
    return hash_value(p);
  }
};
