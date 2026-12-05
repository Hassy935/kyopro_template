#pragma once
#include <Library/geometry/geometry_ld_setting.hpp>
#include <Library/geometry/point3d.hpp>

struct Point3DLD {
  ld x = 0, y = 0, z = 0;

  Point3DLD() = default;
  Point3DLD(ld x_, ld y_, ld z_) : x(x_), y(y_), z(z_) {}
  explicit Point3DLD(const Point3D& p)
    : x(static_cast<ld>(p.x)), y(static_cast<ld>(p.y)), z(static_cast<ld>(p.z)) {}

  static void set_eps(ld eps) {
    assert(std::isfinite(eps) && eps >= 0 && "Point3DLD::set_eps: EPS must be finite and nonnegative");
    geometry_ld_detail::eps = eps;
  }

  static ld eps() {
    return geometry_ld_detail::eps;
  }

  Point3DLD operator+(const Point3DLD& p) const {
    return {x + p.x, y + p.y, z + p.z};
  }

  Point3DLD operator-(const Point3DLD& p) const {
    return {x - p.x, y - p.y, z - p.z};
  }

  Point3DLD operator-() const {
    return {-x, -y, -z};
  }

  Point3DLD& operator+=(const Point3DLD& p) {
    x += p.x;
    y += p.y;
    z += p.z;
    return *this;
  }

  Point3DLD& operator-=(const Point3DLD& p) {
    x -= p.x;
    y -= p.y;
    z -= p.z;
    return *this;
  }

  Point3DLD operator*(ld k) const {
    return {x * k, y * k, z * k};
  }

  Point3DLD operator/(ld k) const {
    assert(k != 0 && "Point3DLD::operator/: zero divisor");
    return {x / k, y / k, z / k};
  }

  Point3DLD& operator*=(ld k) {
    x *= k;
    y *= k;
    z *= k;
    return *this;
  }

  Point3DLD& operator/=(ld k) {
    assert(k != 0 && "Point3DLD::operator/=: zero divisor");
    x /= k;
    y /= k;
    z /= k;
    return *this;
  }

  auto operator<=>(const Point3DLD&) const = default;

  tuple<ld,ld,ld> debug_view() const {
    return {x, y, z};
  }
};

using point3d_ld=Point3DLD;
using p3d_ld=Point3DLD;

inline Point3DLD operator*(ld k, const Point3DLD& p) {
  return p * k;
}

inline istream& operator>>(istream& is, Point3DLD& p) {
  return is >> p.x >> p.y >> p.z;
}

inline ostream& operator<<(ostream& os, const Point3DLD& p) {
  return os << p.x << ' ' << p.y << ' ' << p.z;
}

inline bool approx_eq(const Point3DLD& p, const Point3DLD& q, ld eps = Point3DLD::eps()) {
  assert(std::isfinite(eps) && eps >= 0 && "Point3DLD::approx_eq: EPS must be finite and nonnegative");
  return std::abs(p.x - q.x) <= eps && std::abs(p.y - q.y) <= eps && std::abs(p.z - q.z) <= eps;
}

inline bool is_zero(const Point3DLD& p, ld eps = Point3DLD::eps()) {
  assert(std::isfinite(eps) && eps >= 0 && "Point3DLD::is_zero: EPS must be finite and nonnegative");
  return std::abs(p.x) <= eps && std::abs(p.y) <= eps && std::abs(p.z) <= eps;
}

inline ld dot(const Point3DLD& p, const Point3DLD& q) {
  return p.x * q.x + p.y * q.y + p.z * q.z;
}

inline Point3DLD cross(const Point3DLD& p, const Point3DLD& q) {
  return {p.y * q.z - p.z * q.y,
          p.z * q.x - p.x * q.z,
          p.x * q.y - p.y * q.x};
}

inline ld norm_l1(const Point3DLD& p) {
  return std::abs(p.x) + std::abs(p.y) + std::abs(p.z);
}

inline ld norm_l2_sq(const Point3DLD& p) {
  return dot(p, p);
}

inline ld norm_l2(const Point3DLD& p) {
  return std::hypot(p.x, p.y, p.z);
}

inline ld norm_linf(const Point3DLD& p) {
  return std::max({std::abs(p.x), std::abs(p.y), std::abs(p.z)});
}

inline ld dist_l1(const Point3DLD& p, const Point3DLD& q) {
  return norm_l1(p - q);
}

inline ld dist_l2_sq(const Point3DLD& p, const Point3DLD& q) {
  return norm_l2_sq(p - q);
}

inline ld dist_l2(const Point3DLD& p, const Point3DLD& q) {
  return norm_l2(p - q);
}

inline ld dist_linf(const Point3DLD& p, const Point3DLD& q) {
  return norm_linf(p - q);
}

inline Point3DLD normalize(const Point3DLD& p) {
  const ld scale = norm_linf(p);
  assert(scale != 0 && "Point3DLD::normalize: zero vector");
  const Point3DLD scaled = p / scale;
  return scaled / norm_l2(scaled);
}

inline ld angle(const Point3DLD& p, const Point3DLD& q) {
  const ld sp = norm_linf(p), sq = norm_linf(q);
  assert(sp != 0 && "Point3DLD::angle: first vector is zero");
  assert(sq != 0 && "Point3DLD::angle: second vector is zero");
  const Point3DLD u = p / sp, v = q / sq;
  return std::atan2(norm_l2(cross(u, v)), dot(u, v));
}

inline Point3DLD rot90_x(const Point3DLD& p, ll k = 1) {
  switch ((k % 4 + 4) % 4) {
    case 1: return {p.x, -p.z, p.y};
    case 2: return {p.x, -p.y, -p.z};
    case 3: return {p.x, p.z, -p.y};
    default: return p;
  }
}

inline Point3DLD rot90_y(const Point3DLD& p, ll k = 1) {
  switch ((k % 4 + 4) % 4) {
    case 1: return {p.z, p.y, -p.x};
    case 2: return {-p.x, p.y, -p.z};
    case 3: return {-p.z, p.y, p.x};
    default: return p;
  }
}

inline Point3DLD rot90_z(const Point3DLD& p, ll k = 1) {
  switch ((k % 4 + 4) % 4) {
    case 1: return {-p.y, p.x, p.z};
    case 2: return {-p.x, -p.y, p.z};
    case 3: return {p.y, -p.x, p.z};
    default: return p;
  }
}

inline Point3DLD rotate_x(const Point3DLD& p, ld theta) {
  assert(std::isfinite(theta) && "Point3DLD::rotate_x: angle must be finite");
  const ld c = std::cos(theta), s = std::sin(theta);
  return {p.x, p.y * c - p.z * s, p.y * s + p.z * c};
}

inline Point3DLD rotate_y(const Point3DLD& p, ld theta) {
  assert(std::isfinite(theta) && "Point3DLD::rotate_y: angle must be finite");
  const ld c = std::cos(theta), s = std::sin(theta);
  return {p.x * c + p.z * s, p.y, -p.x * s + p.z * c};
}

inline Point3DLD rotate_z(const Point3DLD& p, ld theta) {
  assert(std::isfinite(theta) && "Point3DLD::rotate_z: angle must be finite");
  const ld c = std::cos(theta), s = std::sin(theta);
  return {p.x * c - p.y * s, p.x * s + p.y * c, p.z};
}
