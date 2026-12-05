#include <Library/geometry/point2d_ld.hpp>
#include <Library/geometry/point3d.hpp>
#include <Library/io/debug.hpp>
#include <Library/io/io.hpp>

#if __has_include(<boost/multiprecision/cpp_bin_float.hpp>)
#include <boost/multiprecision/cpp_bin_float.hpp>
#define POINT2D_LD_TEST_MULTIPRECISION 1
#else
#define POINT2D_LD_TEST_MULTIPRECISION 0
#endif

#ifndef NDEBUG
#include <csignal>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

constexpr ld roundoff = numeric_limits<ld>::epsilon();
constexpr ull seed = 0x2d1d63a17;
int trial = -1;

void check(bool ok, string_view label) {
  if (ok) return;
  cerr << "point2d_ld: " << label;
  if (trial >= 0) cerr << " (seed " << seed << ", trial " << trial << ')';
  cerr << '\n';
  exit(1);
}

bool near(ld actual, ld expected, ld scale = 1) {
  return std::abs(actual - expected) <= (32 * roundoff) * scale;
}

string capture(ostream& stream, auto emit) {
  ostringstream output;
  auto* original = stream.rdbuf(output.rdbuf());
  emit();
  stream.rdbuf(original);
  return output.str();
}

void basic_operations() {
  static_assert(same_as<Point2DLD, point2d_ld> && same_as<Point2DLD, p2d_ld>);
  static_assert(same_as<decltype(Point2DLD::x), ld> && same_as<decltype(Point2DLD::y), ld>);
  static_assert(sizeof(Point2DLD) == 2 * sizeof(ld));
  static_assert(is_constructible_v<Point2DLD, const Point2D&> && !is_convertible_v<Point2D, Point2DLD>);
  static_assert(!is_constructible_v<Point2D, const Point2DLD&> && !is_convertible_v<Point2DLD, Point2D>);
  static_assert(three_way_comparable<Point2DLD, partial_ordering>);

  constexpr ll low = numeric_limits<ll>::min(), high = numeric_limits<ll>::max();
  const p2d_ld p(2.5L, -3.5L), q(-1.5L, 2.0L), origin;
  check(origin.x == 0 && origin.y == 0 && p.x == 2.5L && p.y == -3.5L, "construction");
  check(p2d_ld(p2d(-2, 3)) == p2d_ld(-2, 3) &&
        p2d_ld(p2d(low, high)) == p2d_ld(static_cast<ld>(low), static_cast<ld>(high)), "explicit integer conversion");
  check(p + q == p2d_ld(1, -1.5L) && p - q == p2d_ld(4, -5.5L) && -p == p2d_ld(-2.5L, 3.5L),
        "addition, subtraction and unary minus");
  check(p * -2 == p2d_ld(-5, 7) && -2 * p == p * -2 && p / 2 == p2d_ld(1.25L, -1.75L),
        "scalar multiplication and division");
  p2d_ld r = p;
  check(&(r += q) == &r && r == p + q, "addition assignment");
  check(&(r -= q) == &r && r == p, "subtraction assignment");
  check(&(r *= -2) == &r && r == p * -2, "multiplication assignment");
  check(&(r /= -2) == &r && r == p, "division assignment");
  check(&(r += r) == &r && r == p * 2, "self addition");
  check(&(r -= r) == &r && r == origin, "self subtraction");
  auto [x, y] = p;
  x += 1;
  auto& [rx, ry] = r;
  rx = 3;
  ry = -2;
  const auto& [cx, cy] = r;
  check(x == 3.5L && y == -3.5L && p.x == 2.5L &&
        r == p2d_ld(3, -2) && &cx == &r.x && &cy == &r.y, "structured bindings");
  check(q < p && q <= p && p <= p && p > q && p >= q && p >= p && p != q && p == p,
        "relational operators");
  check(p2d_ld(-0.0L, 0) == origin, "exact equality of signed zeros");

  const ld tiny = numeric_limits<ld>::denorm_min();
  p2d_ld small(tiny, -tiny);
  check(small / tiny == p2d_ld(1, -1), "direct division by tiny nonzero scalar");
  small /= tiny;
  check(small == p2d_ld(1, -1), "direct division assignment by tiny nonzero scalar");
}

void eps_and_ordering() {
  const ld initial = p2d_ld::eps();
  check(initial == 1e-10L, "default EPS");
  const ld e = 0.125L, below = std::nextafter(e, 0.0L), above = std::nextafter(e, 1.0L);
  const p2d_ld o, p(e, -e), q(above, 0), r(below, -below);
  const vc<p2d_ld> values{p, q, o, r, p};
  const vc<p2d_ld> sorted{o, r, p, p, q};
  check(!approx_eq(o, p) && !is_zero(p), "initial EPS applies to existing objects");

  Point2DLD::set_eps(e);
  check(point2d_ld::eps() == e && p2d_ld::eps() == e, "aliases share EPS");
  check(approx_eq(o, p) && is_zero(p) && approx_eq(r, o) && is_zero(r), "inclusive EPS boundary");
  check(!approx_eq(o, q) && !is_zero(q) && !approx_eq(o, p2d_ld(0, -above)) &&
        !is_zero(p2d_ld(0, -above)), "both components checked at the EPS boundary");
  check(approx_eq(p2d_ld(-3, 2), p2d_ld(-3 + e, 2 - e)) && !is_zero(p2d_ld(-3, 2)),
        "componentwise absolute difference away from origin");
  check(!approx_eq(o, p, below) && !is_zero(p, below) &&
        approx_eq(o, q, above) && is_zero(q, above), "explicit EPS overrides current EPS");
  check(approx_eq(o, p) && !is_zero(q) && p2d_ld::eps() == e, "explicit EPS has no side effect");

  const auto check_order = [&] {
    auto ordered = values;
    sort(ordered.begin(), ordered.end());
    check(ordered == sorted && o != p && r < p && p < q, "EPS-independent comparison");
    const set<p2d_ld> points(values.begin(), values.end());
    const map<p2d_ld, int> entries{{p, 1}, {r, 2}, {q, 3}};
    check(points.size() == 4 && points.contains(r) && entries.size() == 3 && entries.at(p) == 1,
          "set and map lexicographic keys");
  };
  check_order();
  p2d_ld::set_eps(0);
  check(p2d_ld::eps() == 0 && !approx_eq(o, p) && !is_zero(p) &&
        approx_eq(p, p) && is_zero(p2d_ld(-0.0L, 0)) && !is_zero(p2d_ld(0, numeric_limits<ld>::denorm_min())),
        "zero EPS");
  check_order();
  p2d_ld::set_eps(initial);
}

void integer_coexistence() {
  const p2d a(3, 4), b(1, 2);
  const p3d c(3, 4, 5), d(1, 2, 1);
  const p2d_ld p(3, 4), q(1, 2);
  static_assert(same_as<decltype(dot(p, q)), ld> && same_as<decltype(cross(p, q)), ld>);
  static_assert(same_as<decltype(dot(a, b)), ll> && same_as<decltype(cross(a, b)), ll>);
  static_assert(same_as<decltype(dot(c, d)), ll> && same_as<decltype(cross(c, d)), Point3D>);
  check(dot(a, b) == 11 && dot(c, d) == 16 && dot(p, q) == 11, "dot overloads");
  check(cross(a, b) == 2 && cross(c, d) == p3d(-6, 2, 2) && cross(p, q) == 2, "cross overloads");
  check(norm_l1(a) == 7 && norm_l1(c) == 12 && norm_l1(p) == 7 &&
        dist_l2_sq(a, b) == 8 && dist_l2_sq(c, d) == 24 && dist_l2_sq(p, q) == 8,
        "norm and distance overloads");
  check(rot90(a) == p2d(-4, 3) && rot90(p) == p2d_ld(-4, 3), "90-degree rotation overloads");
  vc<p2d> ints{{0, -1}, {0, 1}, {0, 0}, {1, 0}};
  sort(nall(ints), arg_less);
  check(ints == vc<p2d>{{0, 0}, {1, 0}, {0, 1}, {0, -1}}, "integer arg_less as sort comparator");
}

void geometry() {
  const p2d_ld p(3, -4), q(-1, -1), o;
  check(dot(p, q) == 1 && dot(q, p) == 1 && dot(p, o) == 0, "dot values");
  check(cross(p, q) == -7 && cross(q, p) == 7 && cross(o, p) == 0, "cross values");
  check(norm_l1(p) == 7 && norm_l2_sq(p) == 25 && norm_l2(p) == 5 && norm_linf(p) == 4,
        "norm values");
  check(dist_l1(p, q) == 7 && dist_l2_sq(p, q) == 25 && dist_l2(p, q) == 5 && dist_linf(p, q) == 4,
        "distance values");
  check(dist_l1(p, p) == 0 && dist_l2_sq(p, p) == 0 && dist_l2(p, p) == 0 && dist_linf(p, p) == 0,
        "zero distances");
  const p2d_ld unit = normalize(p);
  check(near(unit.x, 0.6L) && near(unit.y, -0.8L) && near(norm_l2(unit), 1), "unit vector");

  constexpr ld largest = numeric_limits<ld>::max();
  const ld large = largest / 8, tiny = numeric_limits<ld>::denorm_min();
  const p2d_ld big(3 * large, -4 * large), small(3 * tiny, -4 * tiny);
  check(near(norm_l2(big) / large, 5, 5) && near(dist_l2(big, o) / large, 5, 5), "large hypot");
  check(norm_l2(small) == 5 * tiny && dist_l2(small, o) == 5 * tiny, "tiny hypot");
  check(is_zero(small), "tiny vector is nearly zero");
  check(near(normalize(small).x, 0.6L) && near(normalize(small).y, -0.8L), "tiny nonzero normalization");
  const ld diagonal = 1 / std::sqrt(2.0L);
  const auto big_unit = normalize(p2d_ld(largest, largest));
  check(near(big_unit.x, diagonal) && near(big_unit.y, diagonal), "normalization with unrepresentable original norm");

  const p2d_ld turns[] = {p, {4, 3}, {-3, 4}, {-4, -3}};
  for (ll k = 0; k < 4; ++k) {
    check(rot90(p, k) == turns[k] && rot90(p, k - 4) == turns[k], "all quarter-turns");
  }
  check(rot90(p) == turns[1] && rot90(p, numeric_limits<ll>::min()) == turns[0] &&
        rot90(p, numeric_limits<ll>::max()) == turns[3], "default and extreme quarter-turn counts");
  const auto r = rotate(p2d_ld(1, 0), PI / 4);
  check(near(r.x, diagonal) && near(r.y, diagonal) && near(norm_l2(r), 1), "45-degree rotation");
  const auto back = rotate(p, -PI / 2);
  check(near(back.x, -4, 5) && near(back.y, -3, 5), "negative rotation");

  const ld initial = p2d_ld::eps();
  const ld delta = std::ldexp(1.0L, -20);
  p2d_ld::set_eps(1);
  check(dot(p2d_ld(delta, 0), p2d_ld(1, 0)) == delta &&
        cross(p2d_ld(delta, 0), p2d_ld(0, 1)) == delta &&
        norm_l2(p2d_ld(delta, 0)) == delta && dist_l2(p2d_ld(delta, 0), o) == delta,
        "numerical operations do not round using EPS");
  const auto small_rotation = rotate(p2d_ld(1, 0), delta);
  check(small_rotation.y > 0 && near(small_rotation.y, std::sin(delta), delta), "small angle is not rounded by EPS");
  p2d_ld::set_eps(initial);
}

void angles_and_sort() {
  const p2d_ld o, x(1, 0), y(0, 1);
  const array<p2d_ld, 8> directions{{x, {1, 1}, y, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}}};
  const ld expected[] = {0, PI / 4, PI / 2, 3 * PI / 4, PI, -3 * PI / 4, -PI / 2, -PI / 4};
  for (size_t i = 0; i < directions.size(); ++i) {
    check(near(arg(directions[i]), expected[i], PI), "arguments by axis and quadrant");
  }
  check(arg(p2d_ld(-1, -0.0L)) == PI && arg(p2d_ld(-1, 0.0L)) == PI &&
        arg(p2d_ld(1, -0.0L)) == 0 && !arg_less_ld(p2d_ld(1, -0.0L), x) &&
        !arg_less_ld(x, p2d_ld(1, -0.0L)), "signed-zero branch cuts");

  const ld tiny = numeric_limits<ld>::denorm_min(), largest = numeric_limits<ld>::max();
  const p2d_ld below_negative_axis(-largest, -tiny), below_positive_axis(largest, -tiny);
  const ld branch_arg = arg(below_negative_axis);
  check(-PI < branch_arg && branch_arg < 0 && arg_less_ld(directions[4], below_negative_axis),
        "argument just below the negative x axis");
  check(arg_less_ld(directions.back(), below_positive_axis), "angle rounding to negative zero stays last");
  check(near(angle(x, y), PI / 2, PI) && near(angle(x, -x), PI, PI) && angle(x, 2 * x) == 0,
        "known vector angles");
  check(near(angle(p2d_ld(largest, largest), p2d_ld(tiny, -tiny)), PI / 2, PI) &&
        near(angle(p2d_ld(-tiny, tiny), p2d_ld(largest, largest)), PI / 2, PI), "angle with extreme magnitudes");
  const ld delta = std::sqrt(roundoff);
  check(angle(x, p2d_ld(1, delta)) > 0 &&
        near(angle(x, p2d_ld(1, delta)), std::atan(delta), delta), "nearly parallel angle");
  check(angle(x, p2d_ld(-1, delta)) < PI &&
        near(angle(x, p2d_ld(-1, delta)), PI - std::atan(delta), PI), "nearly opposite angle");
  check(near(angle(x, p2d_ld(delta, 1)), PI / 2 - std::atan(delta), PI), "nearly perpendicular angle");

  vc<p2d_ld> ordered{o};
  ordered.insert(ordered.end(), directions.begin(), directions.end());
  ordered.insert(ordered.begin() + 6, below_negative_axis);
  ordered.push_back(below_positive_axis);
  auto shuffled = ordered;
  mt19937_64 rng(seed);
  shuffle(shuffled.begin(), shuffled.end(), rng);
  sort(nall(shuffled), arg_less_ld);
  check(shuffled == ordered, "angular sort from positive x axis");

  auto samples = ordered;
  samples.insert(samples.end(), {{-0.0L, -0.0L}, {2, 0}, {3, 3}, {-2, -2}, {2, -0.0L}});
  check(!arg_less_ld(x, 2 * x) && !arg_less_ld(2 * x, x), "collinear angles are equivalent");
  const size_t n = samples.size();
  vvc<bool> less(n, vc<bool>(n));
  for (size_t i = 0; i < n; ++i) {
    for (size_t j = 0; j < n; ++j) less[i][j] = arg_less_ld(samples[i], samples[j]);
  }

  const ld initial = p2d_ld::eps();
  p2d_ld::set_eps(largest);
  const auto equivalent = [&](size_t i, size_t j) { return !less[i][j] && !less[j][i]; };
  for (size_t i = 0; i < n; ++i) {
    check(!less[i][i], "angular irreflexivity");
    for (size_t j = 0; j < n; ++j) {
      check(!(less[i][j] && less[j][i]), "angular asymmetry");
      check(less[i][j] == arg_less_ld(samples[i], samples[j]), "EPS-independent angular comparison");
      for (size_t k = 0; k < n; ++k) {
        check(!(less[i][j] && less[j][k]) || less[i][k], "angular transitivity");
        check(!(equivalent(i, j) && equivalent(j, k)) || equivalent(i, k), "angle equivalence transitivity");
      }
    }
  }
  p2d_ld::set_eps(initial);
}

void io_and_debug() {
  const p2d_ld p(1.25L, -2.5L), q(2.0L, 0.5L);
  istringstream in("1.25 -2.5 2 .5 -3.5 4 end");
  p2d_ld read;
  vc<p2d_ld> points(2);
  string extra;
  check(&(in >> read) == &in && read == p, "point input");
  check(bool(in >> points >> extra) && points == vc<p2d_ld>{q, {-3.5L, 4}} && extra == "end", "vector input");

  ostringstream out;
  check(&(out << p) == &out && out.str() == "1.25 -2.5", "default stream format");
  ostringstream formatted;
  formatted << fixed << setprecision(3);
  const auto flags = formatted.flags();
  const auto precision = formatted.precision();
  formatted << p << ' ' << 3.0L;
  check(formatted.str() == "1.250 -2.500 3.000" && formatted.flags() == flags &&
        formatted.precision() == precision, "stream precision and flags");
  check(capture(cout, [&] { show(p); }) == "1.25 -2.5\n", "show format");

  static_assert(same_as<decltype(p.debug_view()), pair<ld,ld>>);
  check(p.debug_view() == pair{1.25L, -2.5L} && (p + q).debug_view() == pair{3.25L, -2.0L}, "debug_view");
  const string actual = capture(cerr, [&] {
    debug(p);
    dbg(p);
    dbg(p+q);
  });
#ifdef LOCAL
  check(actual == "(1.25, -2.5)\n[p] = (1.25, -2.5)\n[p+q] = (3.25, -2)\n", "debug and dbg output");
  const p2d_ld o;
  const vc<p2d_ld> v{p, o};
  const set<p2d_ld> s{p, o};
  const map<p2d_ld, p2d_ld> m{{o, p}, {p, q}};
  const string containers = capture(cerr, [&] {
    debug(v);
    dbg(v);
    debug(s);
    dbg(s);
    debug(m);
    dbg(m);
  });
  check(containers == "(1.25, -2.5) (0, 0) \n[v] = [(1.25, -2.5), (0, 0)]\n"
                      "(0, 0) (1.25, -2.5) \n[s] = [(0, 0), (1.25, -2.5)]\n"
                      "((0, 0),(1.25, -2.5)) ((1.25, -2.5),(2, 0.5)) \n"
                      "[m] = [((0, 0), (1.25, -2.5)), ((1.25, -2.5), (2, 0.5))]\n",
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
  auto coordinate = [&] { return std::ldexp(ld(value(rng)), -3); };
  auto point = [&] { return p2d_ld{coordinate(), coordinate()}; };
  for (trial = 0; trial < 2500; ++trial) {
    const p2d_ld p = point(), q = point(), shift = point();
    const ld k = value(rng), theta = coordinate() / 16;
    check((p + q) - q == p && (p - q) + q == p && dot(p, q) == dot(q, p) &&
          cross(p, q) == -cross(q, p), "arithmetic and product identities");
    if (k != 0) {
      check((p * k) / k == p, "scalar round trip");
    }
    const ld d = dist_l2(p, q);
    check(dist_l1(p, q) == dist_l1(q, p) && dist_l2_sq(p, q) == dist_l2_sq(q, p) &&
          d == dist_l2(q, p) && dist_linf(p, q) == dist_linf(q, p) &&
          dist_l1(p, q) == dist_l1(p + shift, q + shift) &&
          dist_l2_sq(p, q) == dist_l2_sq(p + shift, q + shift) &&
          d == dist_l2(p + shift, q + shift) &&
          dist_linf(p, q) == dist_linf(p + shift, q + shift), "distance properties");
    const ld length = norm_l2(p);
    check(near(norm_l2(rotate(p, theta)), length, length), "rotation preserves L2 norm");
    const auto restored = rotate(rotate(p, theta), -theta);
    check(near(restored.x, p.x, length) && near(restored.y, p.y, length), "opposite rotations");
    if (p != p2d_ld()) check(near(norm_l2(normalize(p)), 1), "unit length");
    const ld eps = std::abs(coordinate());
    const bool expected = std::abs(p.x - q.x) <= eps && std::abs(p.y - q.y) <= eps;
    check(approx_eq(p, q, eps) == expected &&
          is_zero(p, eps) == (std::abs(p.x) <= eps && std::abs(p.y) <= eps), "explicit EPS formulas");
  }
  trial = -1;
}

#if POINT2D_LD_TEST_MULTIPRECISION
using Ref = boost::multiprecision::number<
    boost::multiprecision::cpp_bin_float<256, boost::multiprecision::digit_base_2>>;

void check_reference(ld actual, const Ref& expected, const Ref& scale, string_view label) {
  check(std::isfinite(actual) && abs(Ref(actual) - expected) <= (Ref(64) * roundoff) * scale, label);
}

void high_precision_reference() {
  mt19937_64 rng(seed);
  constexpr int limit = std::min(numeric_limits<ld>::max_exponent / 3, 1500);
  uniform_int_distribution<int> exponent(-limit, limit), mantissa(-1024, 1024);
  auto coordinate = [&] { return std::ldexp(ld(mantissa(rng)), exponent(rng) - 10); };

  for (trial = 0; trial < 600; ++trial) {
    p2d_ld p{coordinate(), coordinate()}, q{coordinate(), coordinate()};
    if (trial % 5 == 0) {
      const ld scale = std::ldexp(1.0L, exponent(rng));
      p = {scale, scale};
      q = {scale, std::nextafter(scale, numeric_limits<ld>::max())};
    }
    const Ref ax = p.x, ay = p.y, bx = q.x, by = q.y;
    const Ref dot_ref = ax*bx + ay*by, cross_ref = ax*by - ay*bx;
    const Ref norm_sq = ax*ax + ay*ay, norm = sqrt(norm_sq);
    const Ref dx = ax - bx, dy = ay - by, dist_sq = dx*dx + dy*dy, dist = sqrt(dist_sq);
    check_reference(dot(p, q), dot_ref, abs(ax*bx) + abs(ay*by), "high-precision dot");
    check_reference(cross(p, q), cross_ref, abs(ax*by) + abs(ay*bx), "high-precision cross");
    if (trial % 5 == 0) {
      check_reference(cross(p, q), cross_ref, abs(cross_ref), "cancelling cross product with powers of two");
      const Ref cancellation = ax*bx - ay*by;
      check_reference(dot(p, {q.x, -q.y}), cancellation, abs(cancellation), "cancelling dot with powers of two");
    }

    check_reference(norm_l2(p), norm, norm, "high-precision L2 norm");
    check_reference(norm_l2_sq(p), norm_sq, norm_sq, "high-precision squared norm");
    check_reference(dist_l2(p, q), dist, dist, "high-precision L2 distance");
    check_reference(dist_l2_sq(p, q), dist_sq, dist_sq, "high-precision squared distance");
    if (norm != 0) {
      const auto unit = normalize(p);
      check_reference(unit.x, ax / norm, 1, "high-precision unit vector x");
      check_reference(unit.y, ay / norm, 1, "high-precision unit vector y");
      if (q != p2d_ld()) {
        check_reference(angle(p, q), atan2(abs(cross_ref), dot_ref), 4, "high-precision vector angle");
      }
    }

    const ld theta = std::ldexp(ld(mantissa(rng)), -7);
    const Ref c = cos(Ref(theta)), s = sin(Ref(theta));
    const auto rotated = rotate(p, theta);
    const Ref coordinate_scale = abs(ax) + abs(ay);
    check_reference(rotated.x, ax*c - ay*s, coordinate_scale, "high-precision rotation x");
    check_reference(rotated.y, ax*s + ay*c, coordinate_scale, "high-precision rotation y");
  }
  trial = -1;
  cout << "point2d_ld: 600 multiprecision reference cases passed\n";
}
#else
void high_precision_reference() {
  cout << "point2d_ld: multiprecision reference skipped; Boost header unavailable\n";
}
#endif

#ifndef NDEBUG
void expect_overflow(const char* message, void (*run)()) {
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
  constexpr const char* set_eps_error = "Point2DLD::set_eps: EPS must be finite and nonnegative";
  constexpr const char* approx_error = "Point2DLD::approx_eq: EPS must be finite and nonnegative";
  constexpr const char* zero_error = "Point2DLD::is_zero: EPS must be finite and nonnegative";
  const struct {
    const char* message;
    void (*run)();
  } cases[] = {
    {set_eps_error, [] { p2d_ld::set_eps(-1); }},
    {set_eps_error, [] { p2d_ld::set_eps(nan); }},
    {set_eps_error, [] { p2d_ld::set_eps(inf); }},
    {approx_error, [] { (void)approx_eq({}, {}, -1); }},
    {approx_error, [] { (void)approx_eq({}, {}, nan); }},
    {approx_error, [] { (void)approx_eq({}, {}, inf); }},
    {zero_error, [] { (void)is_zero({}, -1); }},
    {zero_error, [] { (void)is_zero({}, nan); }},
    {zero_error, [] { (void)is_zero({}, inf); }},
    {"Point2DLD::operator/: zero divisor", [] { (void)(p2d_ld(1, 2) / 0.0L); }},
    {"Point2DLD::operator/: zero divisor", [] { (void)(p2d_ld(1, 2) / -0.0L); }},
    {"Point2DLD::operator/=: zero divisor", [] { p2d_ld p(1, 2); p /= 0.0L; }},
    {"Point2DLD::operator/=: zero divisor", [] { p2d_ld p(1, 2); p /= -0.0L; }},
    {"Point2DLD::normalize: zero vector", [] { (void)normalize({}); }},
    {"Point2DLD::arg: zero vector", [] { (void)arg(p2d_ld(-0.0L, 0)); }},
    {"Point2DLD::angle: first vector is zero", [] { (void)angle({}, {1, 2}); }},
    {"Point2DLD::angle: second vector is zero", [] { (void)angle({1, 2}, {}); }},
    {"Point2DLD::rotate: angle must be finite", [] { (void)rotate({}, nan); }},
    {"Point2DLD::rotate: angle must be finite", [] { (void)rotate({}, inf); }},
    {"Point2DLD::rotate: angle must be finite", [] { (void)rotate({}, -inf); }},
  };
  cout.flush();
  for (const auto& test : cases) expect_overflow(test.message, test.run);
  cout << "point2d_ld: " << size(cases) << " assertion cases passed\n";
}
#else
void invalid_arguments() {
  cout << "point2d_ld: assertions skipped under NDEBUG\n";
}
#endif

} // namespace

int main() {
  basic_operations();
  eps_and_ordering();
  integer_coexistence();
  geometry();
  angles_and_sort();
  io_and_debug();
  random_identities();
  high_precision_reference();
  invalid_arguments();
  cout << "point2d_ld: all checks passed\n";
}
