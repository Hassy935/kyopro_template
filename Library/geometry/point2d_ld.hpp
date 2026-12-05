#pragma once
#include <Library/geometry/geometry_ld_setting.hpp>
#include <Library/geometry/point2d.hpp>
#include <Library/math/constant.hpp>

struct Point2DLD {
  ld x = 0, y = 0;

  Point2DLD() = default;
  Point2DLD(ld x_, ld y_) : x(x_), y(y_) {}
  explicit Point2DLD(const Point2D& p) : x(static_cast<ld>(p.x)), y(static_cast<ld>(p.y)) {}

  static void set_eps(ld eps) {
    assert(std::isfinite(eps) && eps >= 0 && "Point2DLD::set_eps: EPS must be finite and nonnegative");
    geometry_ld_detail::eps = eps;
  }

  static ld eps() {
    return geometry_ld_detail::eps;
  }

  Point2DLD operator+(const Point2DLD& p) const {
    return {x + p.x, y + p.y};
  }

  Point2DLD operator-(const Point2DLD& p) const {
    return {x - p.x, y - p.y};
  }

  Point2DLD operator-() const {
    return {-x, -y};
  }

  Point2DLD& operator+=(const Point2DLD& p) {
    x += p.x;
    y += p.y;
    return *this;
  }

  Point2DLD& operator-=(const Point2DLD& p) {
    x -= p.x;
    y -= p.y;
    return *this;
  }

  Point2DLD operator*(ld k) const {
    return {x * k, y * k};
  }

  Point2DLD operator/(ld k) const {
    assert(k != 0 && "Point2DLD::operator/: zero divisor");
    return {x / k, y / k};
  }

  Point2DLD& operator*=(ld k) {
    x *= k;
    y *= k;
    return *this;
  }

  Point2DLD& operator/=(ld k) {
    assert(k != 0 && "Point2DLD::operator/=: zero divisor");
    x /= k;
    y /= k;
    return *this;
  }

  auto operator<=>(const Point2DLD&) const = default;

  pair<ld,ld> debug_view() const {
    return {x, y};
  }
};

using point2d_ld=Point2DLD;
using p2d_ld=Point2DLD;

inline Point2DLD operator*(ld k, const Point2DLD& p) {
  return p * k;
}

inline istream& operator>>(istream& is, Point2DLD& p) {
  return is >> p.x >> p.y;
}

inline ostream& operator<<(ostream& os, const Point2DLD& p) {
  return os << p.x << ' ' << p.y;
}

inline bool approx_eq(const Point2DLD& p, const Point2DLD& q, ld eps = Point2DLD::eps()) {
  assert(std::isfinite(eps) && eps >= 0 && "Point2DLD::approx_eq: EPS must be finite and nonnegative");
  return std::abs(p.x - q.x) <= eps && std::abs(p.y - q.y) <= eps;
}

inline bool is_zero(const Point2DLD& p, ld eps = Point2DLD::eps()) {
  assert(std::isfinite(eps) && eps >= 0 && "Point2DLD::is_zero: EPS must be finite and nonnegative");
  return std::abs(p.x) <= eps && std::abs(p.y) <= eps;
}

inline ld dot(const Point2DLD& p, const Point2DLD& q) {
  return p.x * q.x + p.y * q.y;
}

inline ld cross(const Point2DLD& p, const Point2DLD& q) {
  return p.x * q.y - p.y * q.x;
}

inline ld norm_l1(const Point2DLD& p) {
  return std::abs(p.x) + std::abs(p.y);
}

inline ld norm_l2_sq(const Point2DLD& p) {
  return dot(p, p);
}

inline ld norm_l2(const Point2DLD& p) {
  return std::hypot(p.x, p.y);
}

inline ld norm_linf(const Point2DLD& p) {
  return std::max(std::abs(p.x), std::abs(p.y));
}

inline ld dist_l1(const Point2DLD& p, const Point2DLD& q) {
  return norm_l1(p - q);
}

inline ld dist_l2_sq(const Point2DLD& p, const Point2DLD& q) {
  return norm_l2_sq(p - q);
}

inline ld dist_l2(const Point2DLD& p, const Point2DLD& q) {
  return norm_l2(p - q);
}

inline ld dist_linf(const Point2DLD& p, const Point2DLD& q) {
  return norm_linf(p - q);
}

inline Point2DLD normalize(const Point2DLD& p) {
  const ld scale = norm_linf(p);
  assert(scale != 0 && "Point2DLD::normalize: zero vector");
  const Point2DLD scaled = p / scale;
  return scaled / norm_l2(scaled);
}

inline Point2DLD rot90(const Point2DLD& p, ll k = 1) {
  switch ((k % 4 + 4) % 4) {
    case 1: return {-p.y, p.x};
    case 2: return {-p.x, -p.y};
    case 3: return {p.y, -p.x};
    default: return p;
  }
}

inline Point2DLD rotate(const Point2DLD& p, ld theta) {
  assert(std::isfinite(theta) && "Point2DLD::rotate: angle must be finite");
  const ld c = std::cos(theta), s = std::sin(theta);
  return {p.x * c - p.y * s, p.x * s + p.y * c};
}

inline ld arg(const Point2DLD& p) {
  assert((p.x != 0 || p.y != 0) && "Point2DLD::arg: zero vector");
  if (p.y == 0) return p.x < 0 ? PI : 0.0L;

  const ld theta = std::atan2(p.y, p.x);
  // 負の x 軸の直下で -PI に丸められた場合も，負の偏角側に置く．
  if (theta <= -PI) return std::nextafter(-PI, 0.0L);
  return std::min(theta, PI);
}

inline ld angle(const Point2DLD& p, const Point2DLD& q) {
  const ld sp = norm_linf(p), sq = norm_linf(q);
  assert(sp != 0 && "Point2DLD::angle: first vector is zero");
  assert(sq != 0 && "Point2DLD::angle: second vector is zero");
  const Point2DLD u = p / sp, v = q / sq;
  return std::atan2(std::abs(cross(u, v)), dot(u, v));
}

inline bool arg_less_ld(const Point2DLD& p, const Point2DLD& q) {
  const bool zp = p.x == 0 && p.y == 0, zq = q.x == 0 && q.y == 0;
  if (zp || zq) return zp && !zq;

  const ld a = arg(p), b = arg(q);
  const bool negative_a = std::signbit(a), negative_b = std::signbit(b);
  if (negative_a != negative_b) return !negative_a;
  return a < b;
}
