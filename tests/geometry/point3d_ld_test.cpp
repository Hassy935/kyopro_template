#include <Library/geometry/point3d_ld.hpp>
#include <Library/geometry/point2d_ld.hpp>
#include <Library/io/debug.hpp>
#include <Library/io/io.hpp>
#include <Library/math/constant.hpp>

#if __has_include(<boost/multiprecision/cpp_bin_float.hpp>)
#include <boost/multiprecision/cpp_bin_float.hpp>
#define POINT3D_LD_TEST_MULTIPRECISION 1
#else
#define POINT3D_LD_TEST_MULTIPRECISION 0
#endif

#ifndef NDEBUG
#include <csignal>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

constexpr ld roundoff = numeric_limits<ld>::epsilon();
constexpr ull seed = 0x3d1d63a17;
int trial = -1;

using QuarterTurn = p3d_ld (*)(const p3d_ld&, ll);
using Rotation = p3d_ld (*)(const p3d_ld&, ld);
constexpr array<QuarterTurn, 3> quarter_turn = {rot90_x, rot90_y, rot90_z};
constexpr array<Rotation, 3> rotation = {rotate_x, rotate_y, rotate_z};
constexpr array<ld p3d_ld::*, 3> component = {&p3d_ld::x, &p3d_ld::y, &p3d_ld::z};

void check(bool ok, string_view label) {
  if (ok) return;
  cerr << "point3d_ld: " << label;
  if (trial >= 0) cerr << " (seed " << seed << ", trial " << trial << ')';
  cerr << '\n';
  exit(1);
}

bool near(ld actual, ld expected, ld scale = 1) {
  return std::abs(actual - expected) <= (32 * roundoff) * scale;
}

bool near_point(const p3d_ld& actual, const p3d_ld& expected, ld scale = 1) {
  return near(actual.x, expected.x, scale) && near(actual.y, expected.y, scale) &&
         near(actual.z, expected.z, scale);
}

string capture(ostream& stream, auto emit) {
  ostringstream output;
  auto* original = stream.rdbuf(output.rdbuf());
  emit();
  stream.rdbuf(original);
  return output.str();
}

void basic_operations() {
  static_assert(same_as<Point3DLD, point3d_ld> && same_as<Point3DLD, p3d_ld>);
  static_assert(same_as<decltype(Point3DLD::x), ld> && same_as<decltype(Point3DLD::y), ld> &&
                same_as<decltype(Point3DLD::z), ld>);
  static_assert(sizeof(Point3DLD) == 3 * sizeof(ld));
  static_assert(is_constructible_v<Point3DLD, const Point3D&> && !is_convertible_v<Point3D, Point3DLD>);
  static_assert(!is_constructible_v<Point3D, const Point3DLD&> && !is_convertible_v<Point3DLD, Point3D>);
  static_assert(three_way_comparable<Point3DLD, partial_ordering>);

  constexpr ll low = numeric_limits<ll>::min(), high = numeric_limits<ll>::max();
  const p3d_ld p(2.5L, -3.5L, 4), q(-1.5L, 2, 1.5L), origin;
  check(origin == p3d_ld(0, 0, 0) && p.x == 2.5L && p.y == -3.5L && p.z == 4, "construction");
  check(p3d_ld(p3d(-2, 3, 5)) == p3d_ld(-2, 3, 5) &&
        p3d_ld(p3d(low, high, 0)) == p3d_ld(static_cast<ld>(low), static_cast<ld>(high), 0),
        "explicit integer conversion");
  check(p + q == p3d_ld(1, -1.5L, 5.5L) && p - q == p3d_ld(4, -5.5L, 2.5L) &&
        -p == p3d_ld(-2.5L, 3.5L, -4), "addition, subtraction and unary minus");
  check(p * -2 == p3d_ld(-5, 7, -8) && -2 * p == p * -2 && p / 2 == p3d_ld(1.25L, -1.75L, 2),
        "scalar multiplication and division");

  p3d_ld r = p;
  check(&(r += q) == &r && r == p + q, "addition assignment");
  check(&(r -= q) == &r && r == p, "subtraction assignment");
  check(&(r *= -2) == &r && r == p * -2, "multiplication assignment");
  check(&(r /= -2) == &r && r == p, "division assignment");
  check(&(r += r) == &r && r == p * 2, "self addition");
  check(&(r -= r) == &r && r == origin, "self subtraction");
  auto [x, y, z] = p;
  z += 1;
  auto& [rx, ry, rz] = r;
  rx = 3;
  ry = -2;
  rz = 1;
  const auto& [cx, cy, cz] = r;
  check(x == 2.5L && y == -3.5L && z == 5 && p.z == 4 && r == p3d_ld(3, -2, 1) &&
        &cx == &r.x && &cy == &r.y && &cz == &r.z, "structured bindings");
  check(q < p && q <= p && p <= p && p > q && p >= q && p >= p && p != q && p == p,
        "relational operators");
  check(p3d_ld(-0.0L, 0, -0.0L) == origin, "signed zero equality");

  const ld tiny = numeric_limits<ld>::denorm_min();
  p3d_ld small(tiny, -tiny, 2 * tiny);
  check(small / tiny == p3d_ld(1, -1, 2), "direct division by tiny nonzero scalar");
  small /= tiny;
  check(small == p3d_ld(1, -1, 2), "direct division assignment by tiny nonzero scalar");
}

void eps_and_ordering() {
  const ld initial = p3d_ld::eps();
  check(initial == 1e-10L && p2d_ld::eps() == initial, "default shared EPS");
  const ld e = 0.125L, below = std::nextafter(e, 0.0L), above = std::nextafter(e, 1.0L);
  const p3d_ld origin, p(e, -e, e), q(e, -e, above), r(e, -e, below);
  const p2d_ld planar_origin, planar(e, -e);
  check(!approx_eq(origin, p) && !is_zero(p), "near comparisons before changing EPS");

  const auto check_order = [&] {
    const p3d_ld a(0, 3, 3), b(1, -1, 3);
    vc<p3d_ld> ordered{p, q, r, origin, p, a, b};
    sort(ordered.begin(), ordered.end());
    check(ordered == vc<p3d_ld>{origin, a, r, p, p, q, b} && r < p && p < q && p != q,
          "EPS-independent lexicographic order over three axes");
    set<p3d_ld> points(ordered.begin(), ordered.end());
    map<p3d_ld, int> entries{{r, 1}, {p, 2}, {q, 3}};
    check(points.size() == 6 && points.contains(p) && entries.size() == 3 && entries.at(p) == 2,
          "distinct set and map keys");
  };
  check_order();

  p2d_ld::set_eps(e);
  check(Point3DLD::eps() == e && p3d_ld::eps() == e && point3d_ld::eps() == e,
        "2D setter and 3D aliases share EPS");
  check(approx_eq(origin, p) && is_zero(p) && approx_eq(r, origin) && is_zero(r) &&
        !approx_eq(origin, q) && !is_zero(q), "existing objects see updated EPS");
  check(approx_eq(p3d_ld(2, -3, 4), p3d_ld(2+e, -3-e, 4+e)), "absolute errors away from origin");
  for (const auto coord : component) {
    p3d_ld one;
    one.*coord = -below;
    check(approx_eq(origin, one) && is_zero(one), "below EPS on each component");
    one.*coord = -e;
    check(approx_eq(origin, one) && is_zero(one), "inclusive EPS on each component");
    one.*coord = -above;
    check(!approx_eq(origin, one) && !is_zero(one), "above EPS on each component");
  }
  check(!approx_eq(origin, p, below) && !is_zero(p, below) &&
        approx_eq(origin, q, above) && is_zero(q, above) && p2d_ld::eps() == e,
        "explicit EPS overrides shared EPS without changing it");

  p3d_ld::set_eps(0);
  check(p2d_ld::eps() == 0 && !approx_eq(planar_origin, planar) && !is_zero(planar),
        "3D setter updates existing 2D objects");
  check(!approx_eq(origin, p) && approx_eq(p, p) && is_zero(p3d_ld(-0.0L, 0, -0.0L)) &&
        !is_zero(p3d_ld(0, 0, numeric_limits<ld>::denorm_min())), "zero EPS");
  check_order();
  p3d_ld::set_eps(initial);
}

void coexistence() {
  const p2d a(3, 4), b(1, 2);
  const p2d_ld af(a), bf(b);
  const p3d c(3, 4, 5), d(1, 2, 1);
  const p3d_ld cf(c), df(d);
  static_assert(same_as<decltype(cross(a, b)), ll> && same_as<decltype(cross(af, bf)), ld> &&
                same_as<decltype(cross(c, d)), p3d> && same_as<decltype(cross(cf, df)), p3d_ld>);
  static_assert(same_as<decltype(dot(c, d)), ll> && same_as<decltype(dot(cf, df)), ld>);
  check(dot(a, b) == 11 && dot(af, bf) == 11 && dot(c, d) == 16 && dot(cf, df) == 16,
        "dot overloads of all four types");
  check(cross(a, b) == 2 && cross(af, bf) == 2 && cross(c, d) == p3d(-6, 2, 2) &&
        cross(cf, df) == p3d_ld(-6, 2, 2), "cross overloads of all four types");
  check(norm_l1(a) == 7 && norm_l1(af) == 7 && norm_l1(c) == 12 && norm_l1(cf) == 12 &&
        dist_l2_sq(a, b) == 8 && dist_l2_sq(af, bf) == 8 && dist_l2_sq(c, d) == 24 && dist_l2_sq(cf, df) == 24,
        "norm and distance overloads of all four types");
  check(rot90_x(c) == p3d(3, -5, 4) && rot90_x(cf) == p3d_ld(3, -5, 4), "3D rot90 overloads");
  vc<p2d> ints{{0, 1}, {1, 0}};
  vc<p2d_ld> floats{p2d_ld(0, 1), p2d_ld(1, 0)};
  sort(nall(ints), arg_less);
  sort(nall(floats), arg_less_ld);
  check(ints.front() == p2d(1, 0) && floats.front() == p2d_ld(1, 0), "2D angle comparator compatibility");
}

void geometry_and_angles() {
  const p3d_ld o, x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
  const p3d_ld p(2, -3, 6), q(-1, 1, 6);
  const auto c = cross(p, q);
  check(dot(p, q) == 31 && dot(q, p) == 31 && dot(p, o) == 0, "dot values and symmetry");
  check(c == p3d_ld(-24, -18, -1) && cross(q, p) == -c &&
        dot(c, p) == 0 && dot(c, q) == 0 && cross(p, 2 * p) == o, "cross properties");
  check(cross(x, y) == z && cross(y, z) == x && cross(z, x) == y && cross(y, x) == -z,
        "right-handed basis");
  check(norm_l1(p) == 11 && norm_l2_sq(p) == 49 && near(norm_l2(p), 7, 7) && norm_linf(p) == 6,
        "norm values");
  check(dist_l1(p, q) == 7 && dist_l2_sq(p, q) == 25 && near(dist_l2(p, q), 5, 5) && dist_linf(p, q) == 4,
        "distance values");
  check(dist_l1(p, p) == 0 && dist_l2_sq(p, p) == 0 && dist_l2(p, p) == 0 && dist_linf(p, p) == 0,
        "zero distances");
  check(near_point(normalize(p), p / 7) && near(norm_l2(normalize(p)), 1), "ordinary unit vector");

  const ld largest = numeric_limits<ld>::max(), tiny = numeric_limits<ld>::denorm_min();
  const ld large = largest / 16;
  const p3d_ld big = p * large, small = p * tiny;
  check(near(norm_l2(big) / large, 7, 7) && near(dist_l2(big, o) / large, 7, 7), "large hypot");
  check(norm_l2(small) == 7 * tiny && dist_l2(small, o) == 7 * tiny, "subnormal hypot");
  check(is_zero(small) && near_point(normalize(small), p / 7), "subnormal nonzero normalization");
  const ld diagonal = 1 / std::sqrt(3.0L);
  check(near_point(normalize({largest, largest, largest}), {diagonal, diagonal, diagonal}),
        "normalization when the original norm would overflow");
  const ld wide_ratio = std::ldexp(1.0L, numeric_limits<ld>::max_exponent / 2);
  const auto mixed = normalize({wide_ratio, -1, 2});
  check(near(mixed.x, 1) && near(mixed.y * wide_ratio, -1) && near(mixed.z * wide_ratio, 2, 2),
        "normalization with very different component magnitudes");

  check(angle(x, 2 * x) == 0 && near(angle(x, -x), PI, PI) &&
        near(angle(x, y), PI / 2, PI) && near(angle(z, p3d_ld(0, 1, 1)), PI / 4, PI),
        "known vector angles");
  check(near(angle(p3d_ld(largest, largest, 0), p3d_ld(tiny, -tiny, 0)), PI / 2, PI),
        "angle with extreme magnitudes");
  check(angle(x, p3d_ld(1, 0, tiny)) == tiny, "subnormal nonzero angle");
  const ld delta = std::sqrt(roundoff);
  check(angle(x, p3d_ld(1, 0, delta)) > 0 &&
        near(angle(x, p3d_ld(1, 0, delta)), std::atan(delta), delta), "nearly parallel angle");
  check(angle(x, p3d_ld(-1, delta, 0)) < PI &&
        near(angle(x, p3d_ld(-1, delta, 0)), PI - std::atan(delta), PI), "nearly opposite angle");
  check(near(angle(x, p3d_ld(delta, 0, 1)), PI / 2 - std::atan(delta), PI), "nearly perpendicular angle");

  const ld initial = p3d_ld::eps();
  p3d_ld::set_eps(1);
  check(dot(p3d_ld(0, 0, delta), z) == delta && cross(x, p3d_ld(0, delta, 0)) == delta * z &&
        norm_l2(delta * z) == delta && dist_l2(delta * z, o) == delta &&
        angle(x, p3d_ld(1, 0, delta)) > 0, "ordinary geometry is not rounded by EPS");
  p3d_ld::set_eps(initial);
}

void rotations() {
  const p3d_ld p(2, -3, 5);
  const p3d_ld expected[3][4] = {
    {p, {2, -5, -3}, {2, 3, -5}, {2, 5, 3}},
    {p, {5, -3, -2}, {-2, -3, -5}, {-5, -3, 2}},
    {p, {3, 2, 5}, {-2, 3, 5}, {-3, -2, 5}},
  };
  check(rot90_x(p) == expected[0][1] && rot90_y(p) == expected[1][1] &&
        rot90_z(p) == expected[2][1], "default quarter-turns");
  for (size_t axis = 0; axis < 3; ++axis) {
    const auto turn = quarter_turn[axis];
    const auto rotate = rotation[axis];
    for (ll k = 0; k < 4; ++k) {
      check(turn(p, k) == expected[axis][k] && turn(p, k - 4) == expected[axis][k], "quarter-turn table");
      check(near_point(rotate(p, k * (PI / 2)), expected[axis][k], 6), "arbitrary rotation agrees with quarter-turn");
    }
    check(turn(p, numeric_limits<ll>::min()) == p && turn(p, numeric_limits<ll>::max()) == expected[axis][3] &&
          turn(p, -1000000000002LL) == expected[axis][2], "large and extreme turn counts");
    check(rotate(p, 0) == p && near_point(rotate(p, -PI / 2), expected[axis][3], 6), "zero and negative rotations");
  }
  const ld s = 1 / std::sqrt(2.0L);
  check(near_point(rotate_x({7, 1, 0}, PI / 4), {7, s, s}) &&
        near_point(rotate_y({0, 7, 1}, PI / 4), {s, 7, s}) &&
        near_point(rotate_z({1, 0, 7}, PI / 4), {s, s, 7}), "right-handed 45-degree rotations");

  const ld initial = p3d_ld::eps();
  const ld delta = std::ldexp(1.0L, -20);
  p3d_ld::set_eps(1);
  check(rotate_x({0, 1, 0}, delta).z > 0 && rotate_y({0, 0, 1}, delta).x > 0 &&
        rotate_z({1, 0, 0}, delta).y > 0, "small angles are not rounded by EPS");
  p3d_ld::set_eps(initial);
}

void io_and_debug() {
  const p3d_ld p(1.25L, -2.5L, 3.75L), q(2, 0.5L, -1.25L);
  istringstream in("1.25 -2.5 3.75 2 .5 -1.25 -3.5 4 0 end");
  p3d_ld read;
  vc<p3d_ld> points(2);
  string extra;
  check(&(in >> read) == &in && read == p, "point input");
  check(bool(in >> points >> extra) && points == vc<p3d_ld>{q, {-3.5L, 4, 0}} && extra == "end",
        "vector input");

  ostringstream out;
  check(&(out << p) == &out && out.str() == "1.25 -2.5 3.75", "default stream format");
  ostringstream formatted;
  formatted << fixed << setprecision(3);
  const auto flags = formatted.flags();
  const auto precision = formatted.precision();
  formatted << p << ' ' << 3.0L;
  check(formatted.str() == "1.250 -2.500 3.750 3.000" &&
        formatted.flags() == flags && formatted.precision() == precision, "stream precision and flags");
  check(capture(cout, [&] { show(p); }) == "1.25 -2.5 3.75\n", "show format");

  static_assert(same_as<decltype(p.debug_view()), tuple<ld,ld,ld>>);
  check(p.debug_view() == tuple{1.25L, -2.5L, 3.75L} && (p + q).debug_view() == tuple{3.25L, -2.0L, 2.5L},
        "debug_view of const and temporary points");
  const string actual = capture(cerr, [&] {
    debug(p);
    dbg(p);
    dbg(p+q);
  });
#ifdef LOCAL
  check(actual == "(1.25, -2.5, 3.75)\n[p] = (1.25, -2.5, 3.75)\n[p+q] = (3.25, -2, 2.5)\n",
        "debug and dbg output");
  const p3d_ld o;
  const vc<p3d_ld> v{p, o};
  const set<p3d_ld> s{p, o};
  const map<p3d_ld, p3d_ld> m{{o, p}, {p, q}};
  const string containers = capture(cerr, [&] {
    debug(v);
    dbg(v);
    debug(s);
    dbg(s);
    debug(m);
    dbg(m);
  });
  check(containers == "(1.25, -2.5, 3.75) (0, 0, 0) \n[v] = [(1.25, -2.5, 3.75), (0, 0, 0)]\n"
                      "(0, 0, 0) (1.25, -2.5, 3.75) \n[s] = [(0, 0, 0), (1.25, -2.5, 3.75)]\n"
                      "((0, 0, 0),(1.25, -2.5, 3.75)) ((1.25, -2.5, 3.75),(2, 0.5, -1.25)) \n"
                      "[m] = [((0, 0, 0), (1.25, -2.5, 3.75)), ((1.25, -2.5, 3.75), (2, 0.5, -1.25))]\n",
        "container debug output");
#else
  int calls = 0;
  const string skipped = capture(cerr, [&] {
    debug(++calls);
    dbg(++calls);
  });
  check(actual.empty() && skipped.empty() && calls == 0, "non-LOCAL debug does not print or evaluate");
#endif
}

void random_identities() {
  mt19937_64 rng(seed);
  uniform_int_distribution<int> value(-1024, 1024);
  const auto coordinate = [&] { return std::ldexp(ld(value(rng)), -3); };
  const auto point = [&] { return p3d_ld{coordinate(), coordinate(), coordinate()}; };

  for (trial = 0; trial < 2500; ++trial) {
    const p3d_ld p = point(), q = point(), shift = point();
    const auto c = cross(p, q);
    check((p + q) - q == p && (p - q) + q == p && dot(p, q) == dot(q, p) &&
          cross(q, p) == -c && dot(c, p) == 0 && dot(c, q) == 0, "arithmetic and product properties");
    const ld k = value(rng);
    if (k != 0) check((p * k) / k == p, "scalar round trip");

    const ld dx = p.x - q.x, dy = p.y - q.y, dz = p.z - q.z;
    const ld d1 = std::abs(dx) + std::abs(dy) + std::abs(dz);
    const ld d2 = dx*dx + dy*dy + dz*dz, di = std::max({std::abs(dx), std::abs(dy), std::abs(dz)});
    const ld length = std::sqrt(d2);
    check(dist_l1(p, q) == d1 && dist_l1(q, p) == d1 && dist_l1(p + shift, q + shift) == d1 &&
          dist_l2_sq(p, q) == d2 && dist_l2_sq(q, p) == d2 && dist_l2_sq(p + shift, q + shift) == d2 &&
          dist_linf(p, q) == di && dist_linf(q, p) == di && dist_linf(p + shift, q + shift) == di &&
          near(dist_l2(p, q), length, length) && near(dist_l2(q, p), length, length) &&
          near(dist_l2(p + shift, q + shift), length, length), "distance formulas, symmetry and translation");
    const ld eps = std::abs(coordinate());
    check(approx_eq(p, q, eps) == (std::abs(dx) <= eps && std::abs(dy) <= eps && std::abs(dz) <= eps) &&
          is_zero(p, eps) == (std::abs(p.x) <= eps && std::abs(p.y) <= eps && std::abs(p.z) <= eps),
          "explicit EPS definitions");
    if (p != p3d_ld()) {
      check(near(norm_l2(normalize(p)), 1), "unit length");
      if (q != p3d_ld()) {
        const ld theta = angle(p, q);
        check(0 <= theta && theta <= PI && near(theta, angle(q, p), PI), "angle range and symmetry");
      }
    }

    const ld a = coordinate() / 16, b = coordinate() / 16;
    const ll ka = value(rng), kb = value(rng);
    const ld length_p = norm_l2(p);
    for (size_t axis = 0; axis < 3; ++axis) {
      const auto turn = quarter_turn[axis];
      const auto rotate = rotation[axis];
      const auto axial = component[axis];
      const auto r = rotate(p, a), t = turn(p, ka);
      check(r.*axial == p.*axial && t.*axial == p.*axial, "axis component is preserved");
      check(near(norm_l2(r), length_p, length_p) && near(norm_l2(t), length_p, length_p),
            "rotations preserve L2 norm");
      check(near_point(rotate(r, b), rotate(p, a + b), length_p) &&
            near_point(rotate(r, -a), p, length_p) && turn(t, kb) == turn(p, ka + kb),
            "rotation composition and inverse");
    }
  }
  trial = -1;
}

#if POINT3D_LD_TEST_MULTIPRECISION
using Ref = boost::multiprecision::number<
    boost::multiprecision::cpp_bin_float<256, boost::multiprecision::digit_base_2>>;
using WidePoint = array<Ref, 3>;

void check_reference(ld actual, const Ref& expected, const Ref& scale, string_view label) {
  check(std::isfinite(actual) && abs(Ref(actual) - expected) <= (Ref(64) * roundoff) * scale, label);
}

Ref squared_length(const WidePoint& p) {
  return p[0]*p[0] + p[1]*p[1] + p[2]*p[2];
}

void high_precision_reference() {
  mt19937_64 rng(seed);
  constexpr int limit = std::min(numeric_limits<ld>::max_exponent / 3, 1500);
  uniform_int_distribution<int> exponent(-limit, limit), mantissa(-1024, 1024);
  const auto coordinate = [&] { return std::ldexp(ld(mantissa(rng)), exponent(rng) - 10); };
  for (trial = 0; trial < 600; ++trial) {
    p3d_ld p{coordinate(), coordinate(), coordinate()}, q{coordinate(), coordinate(), coordinate()};
    if (trial % 5 == 0) {
      const ld scale = std::ldexp(1.0L, exponent(rng));
      p = {scale, scale, scale};
      q = {scale, std::nextafter(scale, numeric_limits<ld>::max()), scale};
    }
    const WidePoint a{p.x, p.y, p.z}, b{q.x, q.y, q.z};
    const Ref dot_ref = a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
    check_reference(dot(p, q), dot_ref, abs(a[0]*b[0]) + abs(a[1]*b[1]) + abs(a[2]*b[2]),
                    "high-precision dot");
    const p3d_ld c = cross(p, q);
    WidePoint cross_ref;
    for (size_t axis = 0; axis < 3; ++axis) {
      const size_t u = (axis + 1) % 3, v = (axis + 2) % 3;
      const Ref lhs = a[u]*b[v], rhs = a[v]*b[u];
      cross_ref[axis] = lhs - rhs;
      check_reference(c.*component[axis], cross_ref[axis], abs(lhs) + abs(rhs), "high-precision cross");
    }
    if (trial % 5 == 0) {
      check_reference(c.z, cross_ref[2], abs(cross_ref[2]), "cancelling cross with powers of two");
      const Ref cancellation = a[0]*b[0] - a[1]*b[1];
      check_reference(dot(p, {q.x, -q.y, 0}), cancellation, abs(cancellation), "cancelling dot with powers of two");
    }

    const WidePoint delta{a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    const Ref norm_sq = squared_length(a), distance_sq = squared_length(delta);
    const Ref norm = sqrt(norm_sq), distance = sqrt(distance_sq);
    check_reference(norm_l2(p), norm, norm, "high-precision L2 norm");
    check_reference(norm_l2_sq(p), norm_sq, norm_sq, "high-precision squared norm");
    check_reference(dist_l2(p, q), distance, distance, "high-precision L2 distance");
    check_reference(dist_l2_sq(p, q), distance_sq, distance_sq, "high-precision squared distance");

    if (norm != 0) {
      const auto unit = normalize(p);
      for (size_t axis = 0; axis < 3; ++axis) {
        check_reference(unit.*component[axis], a[axis] / norm, 1, "high-precision unit component");
      }
      if (q != p3d_ld()) {
        const Ref sin_term = sqrt(squared_length(cross_ref));
        check_reference(angle(p, q), atan2(sin_term, dot_ref), 4, "high-precision vector angle");
      }
    }

    const ld theta = std::ldexp(ld(mantissa(rng)), -7);
    const Ref cosine = cos(Ref(theta)), sine = sin(Ref(theta));
    for (size_t axis = 0; axis < 3; ++axis) {
      const size_t u = (axis + 1) % 3, v = (axis + 2) % 3;
      const auto rotated = rotation[axis](p, theta);
      const Ref planar_scale = abs(a[u]) + abs(a[v]);
      check(rotated.*component[axis] == p.*component[axis], "wide rotation axial component");
      check_reference(rotated.*component[u], a[u]*cosine - a[v]*sine, planar_scale, "high-precision rotation");
      check_reference(rotated.*component[v], a[u]*sine + a[v]*cosine, planar_scale, "high-precision rotation");
    }
  }
  trial = -1;
  cout << "point3d_ld: 600 multiprecision reference cases passed\n";
}
#else
void high_precision_reference() {
  cout << "point3d_ld: multiprecision reference skipped; Boost header unavailable\n";
}
#endif

#ifndef NDEBUG
void expect_assertion(const char* message, void (*run)()) {
  int pipe_fds[2];
  check(pipe(pipe_fds) == 0, "create assertion pipe");
  const pid_t child = fork();
  check(child >= 0, "fork assertion case");
  if (child == 0) {
    const rlimit no_core{0, 0};
    if (setrlimit(RLIMIT_CORE, &no_core) != 0 || dup2(pipe_fds[1], STDERR_FILENO) < 0) _exit(2);
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    run();
    _exit(0);
  }

  close(pipe_fds[1]);
  string diagnostics;
  char buffer[512];
  for (;;) {
    const ssize_t length = read(pipe_fds[0], buffer, sizeof(buffer));
    if (length == 0) break;
    if (length < 0 && errno == EINTR) continue;
    check(length > 0, "read assertion diagnostic");
    diagnostics.append(buffer, static_cast<size_t>(length));
  }
  close(pipe_fds[0]);
  int status = 0;
  pid_t waited;
  do {
    waited = waitpid(child, &status, 0);
  } while (waited < 0 && errno == EINTR);

  if (waited != child || !WIFSIGNALED(status) || WTERMSIG(status) != SIGABRT ||
      !diagnostics.contains(message) || diagnostics.contains("runtime error:") ||
      diagnostics.contains("Sanitizer")) {
    cerr << "Expected SIGABRT with " << message << " (status " << status << ")\n" << diagnostics;
    check(false, "overflow assertion");
  }
}

void invalid_arguments() {
  constexpr ld nan = numeric_limits<ld>::quiet_NaN(), inf = numeric_limits<ld>::infinity();
  constexpr const char* set_eps_error = "Point3DLD::set_eps: EPS must be finite and nonnegative";
  constexpr const char* approx_error = "Point3DLD::approx_eq: EPS must be finite and nonnegative";
  constexpr const char* zero_error = "Point3DLD::is_zero: EPS must be finite and nonnegative";
  const struct {
    const char* message;
    void (*run)();
  } cases[] = {
    {set_eps_error, [] { p3d_ld::set_eps(-1); }},
    {set_eps_error, [] { p3d_ld::set_eps(nan); }},
    {set_eps_error, [] { p3d_ld::set_eps(inf); }},
    {approx_error, [] { (void)approx_eq(p3d_ld(), p3d_ld(), -1); }},
    {approx_error, [] { (void)approx_eq(p3d_ld(), p3d_ld(), nan); }},
    {approx_error, [] { (void)approx_eq(p3d_ld(), p3d_ld(), inf); }},
    {zero_error, [] { (void)is_zero(p3d_ld(), -1); }},
    {zero_error, [] { (void)is_zero(p3d_ld(), nan); }},
    {zero_error, [] { (void)is_zero(p3d_ld(), inf); }},
    {"Point3DLD::operator/: zero divisor", [] { (void)(p3d_ld(1, 2, 3) / 0.0L); }},
    {"Point3DLD::operator/: zero divisor", [] { (void)(p3d_ld(1, 2, 3) / -0.0L); }},
    {"Point3DLD::operator/=: zero divisor", [] { p3d_ld p(1, 2, 3); p /= 0.0L; }},
    {"Point3DLD::operator/=: zero divisor", [] { p3d_ld p(1, 2, 3); p /= -0.0L; }},
    {"Point3DLD::normalize: zero vector", [] { (void)normalize(p3d_ld(-0.0L, 0, 0)); }},
    {"Point3DLD::angle: first vector is zero", [] { (void)angle({}, p3d_ld(1, 2, 3)); }},
    {"Point3DLD::angle: second vector is zero", [] { (void)angle(p3d_ld(1, 2, 3), {}); }},
    {"Point3DLD::rotate_x: angle must be finite", [] { (void)rotate_x({}, nan); }},
    {"Point3DLD::rotate_x: angle must be finite", [] { (void)rotate_x({}, inf); }},
    {"Point3DLD::rotate_x: angle must be finite", [] { (void)rotate_x({}, -inf); }},
    {"Point3DLD::rotate_y: angle must be finite", [] { (void)rotate_y({}, nan); }},
    {"Point3DLD::rotate_y: angle must be finite", [] { (void)rotate_y({}, inf); }},
    {"Point3DLD::rotate_y: angle must be finite", [] { (void)rotate_y({}, -inf); }},
    {"Point3DLD::rotate_z: angle must be finite", [] { (void)rotate_z({}, nan); }},
    {"Point3DLD::rotate_z: angle must be finite", [] { (void)rotate_z({}, inf); }},
    {"Point3DLD::rotate_z: angle must be finite", [] { (void)rotate_z({}, -inf); }},
  };
  cout.flush();
  for (const auto& test : cases) expect_assertion(test.message, test.run);
  cout << "point3d_ld: " << size(cases) << " assertion cases passed\n";
}
#else
void invalid_arguments() {
  cout << "point3d_ld: assertions skipped under NDEBUG\n";
}
#endif

} // namespace

int main() {
  basic_operations();
  eps_and_ordering();
  coexistence();
  geometry_and_angles();
  rotations();
  io_and_debug();
  random_identities();
  high_precision_reference();
  invalid_arguments();
  cout << "point3d_ld: all checks passed\n";
}
