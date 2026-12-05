#include <Library/geometry/point3d.hpp>
#include <Library/geometry/point2d.hpp>
#include <Library/io/debug.hpp>

#if __has_include(<boost/unordered_set.hpp>) && __has_include(<boost/unordered_map.hpp>)
#include <boost/unordered_set.hpp>
#include <boost/unordered_map.hpp>
#define POINT3D_TEST_BOOST_HASH 1
#else
#define POINT3D_TEST_BOOST_HASH 0
#endif

#if __has_include(<boost/multiprecision/cpp_int.hpp>)
#include <boost/multiprecision/cpp_int.hpp>
#define POINT3D_TEST_CPP_INT 1
#else
#define POINT3D_TEST_CPP_INT 0
#endif

#ifndef NDEBUG
#include <csignal>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

constexpr ll lo = numeric_limits<ll>::min(), hi = numeric_limits<ll>::max();
constexpr ull seed = 0x3d63a17;
int trial = -1;

using Rotate90 = p3d (*)(const p3d&, ll);
using Rotate45 = p3d (*)(const p3d&);
constexpr array<Rotate90, 3> quarter_turn = {rot90_x, rot90_y, rot90_z};
constexpr array<Rotate45, 3> eighth_turn = {rot45_x, rot45_y, rot45_z};
constexpr array<ll p3d::*, 3> component = {&p3d::x, &p3d::y, &p3d::z};

void check(bool ok, string_view label) {
  if (ok) return;
  cerr << "point3d: " << label;
  if (trial >= 0) cerr << " (seed " << seed << ", trial " << trial << ')';
  cerr << '\n';
  exit(1);
}

string capture(ostream& stream, auto emit) {
  ostringstream output;
  auto* original = stream.rdbuf(output.rdbuf());
  emit();
  stream.rdbuf(original);
  return output.str();
}

void basic_operations() {
  static_assert(same_as<point3d, Point3D> && same_as<p3d, Point3D>);
  static_assert(same_as<decltype(p3d::x), ll> && same_as<decltype(p3d::y), ll> &&
                same_as<decltype(p3d::z), ll>);
  static_assert(three_way_comparable<p3d, strong_ordering>);

  const p3d p(2, -3, 5), q(-4, 6, 1);
  check(Point3D() == p3d(0, 0, 0) && p.x == 2 && p.y == -3 && p.z == 5, "construction");
  check(p + q == p3d(-2, 3, 6) && p - q == p3d(6, -9, 4), "addition and subtraction");
  check(-p == p3d(-2, 3, -5), "unary minus");
  check(p * -2 == p3d(-4, 6, -10) && -2 * p == p * -2 && p * 0 == p3d() && 0 * p == p3d(),
        "scalar multiplication");

  p3d r = p;
  check(&(r += q) == &r && r == p + q, "addition assignment");
  check(&(r -= q) == &r && r == p, "subtraction assignment");
  check(&(r *= -2) == &r && r == p * -2, "multiplication assignment");
  check(&(r += r) == &r && r == p * -4, "self addition");
  r = {lo, 0, hi};
  check(&(r -= r) == &r && r == p3d(), "self subtraction at limits");
  r = {hi, hi, lo};
  r *= 0;
  check(r == p3d(), "multiplication by zero at limits");

  check(q < p && q <= p && p <= p && p > q && p >= q && p >= p && p != q && p == p,
        "relational operators");
  vc<p3d> points = {{1, 2, 1}, {0, 4, 3}, {1, 0, 8}, {1, 2, -1}, {1, 2, 1}};
  sort(points.begin(), points.end());
  check(points == vc<p3d>{{0, 4, 3}, {1, 0, 8}, {1, 2, -1}, {1, 2, 1}, {1, 2, 1}}, "lexicographic sort");

  auto [x, y, z] = p;
  z = 6;
  check(x == 2 && y == -3 && z == 6 && p.z == 5, "structured binding by value");
  auto& [rx, ry, rz] = r;
  rx = -1;
  ry = 3;
  rz = 5;
  const auto& [cx, cy, cz] = r;
  check(r == p3d(-1, 3, 5) && &cx == &r.x && &cy == &r.y && &cz == &r.z, "structured binding by reference");

  istringstream in("2 -3 5 -4 6 1 -1 3 5 end");
  p3d input;
  vc<p3d> values(2);
  string extra;
  check(&(in >> input) == &in && input == p, "istream");
  check(bool(in >> values >> extra) && values == vc<p3d>{q, r} && extra == "end", "vector input");
  ostringstream out;
  check(&(out << p) == &out && out.str() == "2 -3 5", "ostream");
  check(capture(cout, [&] { show(p); }) == "2 -3 5\n", "show");
}

void overloaded_geometry() {
  const p2d a(2, -3), b(1, 4);
  const p3d p(2, -3, 5), q(1, 4, 2);
  static_assert(same_as<decltype(cross(a, b)), ll> && same_as<decltype(cross(p, q)), p3d>);
  check(dot(a, b) == -10 && dot(p, q) == 0, "dot overloads");
  check(cross(a, b) == 11 && cross(p, q) == p3d(-26, 1, 11), "cross overloads");
  check(norm_l1(a) == 5 && norm_l1(p) == 10 &&
        norm_l2_sq(a) == 13 && norm_l2_sq(p) == 38 &&
        norm_linf(a) == 3 && norm_linf(p) == 5, "norm overloads");
  check(dist_l1(a, b) == 8 && dist_l1(p, q) == 11 &&
        dist_l2_sq(a, b) == 50 && dist_l2_sq(p, q) == 59 &&
        dist_linf(a, b) == 7 && dist_linf(p, q) == 7, "distance overloads");
}

void debug_output() {
  const p3d p(-3, 4, -2), q(5, -2, 1), zero, edge(lo, 0, hi);
  static_assert(same_as<decltype(p.debug_view()), tuple<ll,ll,ll>>);
  check(p.debug_view() == tuple{-3LL, 4LL, -2LL} && zero.debug_view() == tuple{0LL, 0LL, 0LL},
        "debug_view of const points");
  check(edge.debug_view() == tuple{lo, 0LL, hi} && (p + q).debug_view() == tuple{2LL, 2LL, -1LL},
        "debug_view at limits and on a temporary");
  const string points = capture(cerr, [&] {
    debug(p);
    dbg(p);
    dbg(p+q);
    debug(zero);
    debug(edge);
  });
#ifdef LOCAL
  check(points == "(-3, 4, -2)\n[p] = (-3, 4, -2)\n[p+q] = (2, 2, -1)\n(0, 0, 0)\n"
                  "(-9223372036854775808, 0, 9223372036854775807)\n", "point debug output");

  const auto expect = [](string_view label, auto emit, string_view first, string_view reversed = {}) {
    const string actual = capture(cerr, emit);
    if (actual != first && (reversed.empty() || actual != reversed)) {
      cerr << "point3d: unexpected debug output " << quoted(actual) << '\n';
      check(false, label);
    }
  };
  expect("ordered containers", [&] {
    const vc<p3d> v{zero, p};
    const set<p3d> s{zero, p};
    const map<p3d, p3d> m{{p, zero}, {zero, p}};
    debug(v);
    dbg(v);
    debug(s);
    dbg(s);
    debug(m);
    dbg(m);
  }, "(0, 0, 0) (-3, 4, -2) \n[v] = [(0, 0, 0), (-3, 4, -2)]\n"
     "(-3, 4, -2) (0, 0, 0) \n[s] = [(-3, 4, -2), (0, 0, 0)]\n"
     "((-3, 4, -2),(0, 0, 0)) ((0, 0, 0),(-3, 4, -2)) \n"
     "[m] = [((-3, 4, -2), (0, 0, 0)), ((0, 0, 0), (-3, 4, -2))]\n");
  const unordered_set<p3d> s{p, zero};
  const unordered_map<p3d, ll> m{{p, 7}, {zero, 9}};
  expect("debug unordered_set", [&] { debug(s); }, "(-3, 4, -2) (0, 0, 0) \n", "(0, 0, 0) (-3, 4, -2) \n");
  expect("dbg unordered_set", [&] { dbg(s); },
         "[s] = [(-3, 4, -2), (0, 0, 0)]\n", "[s] = [(0, 0, 0), (-3, 4, -2)]\n");
  expect("debug unordered_map", [&] { debug(m); },
         "((-3, 4, -2),7) ((0, 0, 0),9) \n", "((0, 0, 0),9) ((-3, 4, -2),7) \n");
  expect("dbg unordered_map", [&] { dbg(m); },
         "[m] = [((-3, 4, -2), 7), ((0, 0, 0), 9)]\n", "[m] = [((0, 0, 0), 9), ((-3, 4, -2), 7)]\n");
#if POINT3D_TEST_BOOST_HASH
  const boost::unordered_set<p3d> bs{p, zero};
  const boost::unordered_map<p3d, ll> bm{{p, 7}, {zero, 9}};
  expect("debug Boost unordered_set", [&] { debug(bs); },
         "[(-3, 4, -2), (0, 0, 0)]\n", "[(0, 0, 0), (-3, 4, -2)]\n");
  expect("dbg Boost unordered_set", [&] { dbg(bs); },
         "[bs] = [(-3, 4, -2), (0, 0, 0)]\n", "[bs] = [(0, 0, 0), (-3, 4, -2)]\n");
  expect("debug Boost unordered_map", [&] { debug(bm); },
         "[((-3, 4, -2), 7), ((0, 0, 0), 9)]\n", "[((0, 0, 0), 9), ((-3, 4, -2), 7)]\n");
  expect("dbg Boost unordered_map", [&] { dbg(bm); },
         "[bm] = [((-3, 4, -2), 7), ((0, 0, 0), 9)]\n", "[bm] = [((0, 0, 0), 9), ((-3, 4, -2), 7)]\n");
#endif
#else
  check(points.empty(), "non-LOCAL point debug output");
  int evaluations = 0;
  const string output = capture(cerr, [&] {
    debug(++evaluations);
    dbg(++evaluations);
  });
  check(output.empty() && evaluations == 0, "non-LOCAL debug arguments");
#endif
}

void geometry_and_rotation() {
  const p3d x(1, 0, 0), y(0, 1, 0), z(0, 0, 1), o;
  const p3d p(2, -3, 5), q(1, 4, -2);
  check(cross(x, y) == z && cross(y, z) == x && cross(z, x) == y && cross(y, x) == -z,
        "right-handed unit vectors");
  check(dot(p, q) == -20 && dot(q, p) == -20 && dot(o, q) == 0, "dot product");
  check(cross(p, q) == p3d(-14, 9, 11) && cross(q, p) == -cross(p, q), "cross product");
  check(cross(p, 3 * p) == o && cross(p, o) == o, "parallel and zero cross product");
  check(norm_l1(o) == 0 && norm_l2_sq(o) == 0 && norm_linf(o) == 0, "zero norms");
  check(dist_l1(p, p) == 0 && dist_l2_sq(p, p) == 0 && dist_linf(p, p) == 0, "same point distances");

  const p3d expected[3][4] = {
    {p, {2, -5, -3}, {2, 3, -5}, {2, 5, 3}},
    {p, {5, -3, -2}, {-2, -3, -5}, {-5, -3, 2}},
    {p, {3, 2, 5}, {-2, 3, 5}, {-3, -2, 5}},
  };
  check(rot90_x(p) == expected[0][1] && rot90_y(p) == expected[1][1] &&
        rot90_z(p) == expected[2][1], "default quarter-turns");
  const p3d expected45[] = {{2, -8, 2}, {7, -3, 3}, {5, -1, 5}};
  const p3d expected_twice[] = {{2, -10, -6}, {10, -3, -4}, {6, 4, 5}};
  for (size_t axis = 0; axis < 3; ++axis) {
    const auto turn = quarter_turn[axis];
    for (ll k = 0; k < 4; ++k) {
      check(turn(p, k) == expected[axis][k] && turn(p, k - 4) == expected[axis][k], "quarter-turn table");
    }
    check(turn(p, lo) == p && turn(p, lo + 1) == expected[axis][1] &&
          turn(p, hi) == expected[axis][3] && turn(p, 1000000000002LL) == expected[axis][2],
          "extreme quarter-turn counts");
    const auto transform = eighth_turn[axis];
    check(transform(p) == expected45[axis] && transform(transform(p)) == expected_twice[axis], "45-degree transforms");
  }
}

void boundaries() {
  const p3d p(lo, hi, lo), q(lo + 1, hi - 1, lo + 1);
  check(q + p3d(-1, 1, -1) == p && q - p3d(1, -1, 1) == p, "coordinate sums at limits");
  check(-p3d(-hi, hi, -hi) == p3d(hi, -hi, hi), "unary minus near limits");
  check(p3d(1, 0, 1) * lo == p3d(lo, 0, lo) && hi * p3d(0, 1, 0) == p3d(0, hi, 0),
        "scalar multiplication at limits");
  p3d r = q;
  r += {-1, 1, -1};
  check(r == p, "addition assignment at limits");
  r = q;
  r -= {1, -1, 1};
  check(r == p, "subtraction assignment at limits");
  r *= 1;
  check(r == p, "multiplication assignment at limits");

  check(dot(p, {1, 0, 0}) == lo && dot(p, {0, 1, 0}) == hi, "dot at limits");
  check(dot({hi, hi, hi}, {hi, -hi + 3, -2}) == hi &&
        dot({hi, hi, lo}, {hi, -hi, 1}) == lo, "dot cancellation at limits");
  check(cross({0, lo, 0}, {0, 0, 1}) == p3d(lo, 0, 0) &&
        cross({hi, hi, hi}, {hi - 1, hi, hi}) == p3d(0, -hi, hi), "cross limits and cancellation");

  constexpr ll root = 3037000499LL, square = 9223372030926249001LL;
  check(norm_l1({hi - 2, 1, -1}) == hi && norm_linf({-hi, hi, 2}) == hi &&
        norm_l2_sq({0, -root, 2}) == square + 4, "large norms");
  check(dist_l1(p, {-3, hi - 1, lo + 1}) == hi &&
        dist_linf(p, {-1, hi, lo}) == hi &&
        dist_l2_sq(p, {lo, hi - 2, lo + root}) == square + 4, "large distances");
  check(dist_l1(p, p) == 0 && dist_l2_sq(p, p) == 0 && dist_linf(p, p) == 0, "extreme point to itself");

  check(rot90_x({lo, lo, hi}) == p3d(lo, -hi, lo) &&
        rot90_y({hi, lo, lo}) == p3d(lo, lo, -hi) &&
        rot90_z({lo, hi, lo}) == p3d(-hi, lo, lo), "quarter-turns at limits");
  check(rot90_x({lo, hi, lo}, -1) == p3d(lo, lo, -hi) &&
        rot90_y({lo, lo, hi}, -1) == p3d(-hi, lo, lo) &&
        rot90_z({hi, lo, lo}, -1) == p3d(lo, -hi, lo), "negative quarter-turns at limits");
  check(rot45_x({lo, lo, 0}) == p3d(lo, lo, lo) &&
        rot45_y({0, lo, lo}) == p3d(lo, lo, lo) &&
        rot45_z({lo, 0, lo}) == p3d(lo, lo, lo), "45-degree transforms at limits");
}

template<class Set, class Map>
void hash_containers(string_view label) {
  Set points;
  Map counts;
  const vc<p3d> values = {{-3, 2, 0}, {2, -3, 0}, {-3, 0, 2}, {0, 2, -3},
                          {lo, hi, lo}, {hi, lo, hi}, {lo, lo, hi}, {hi, hi, hi}};
  ll i = 0;
  for (const auto& p : values) check(points.insert(p).second && counts.emplace(p, ++i).second, label);
  check(!points.insert(values.front()).second && !counts.emplace(values.front(), -1).second, label);
  check(points.size() == values.size() && counts.size() == values.size(), label);
  i = 0;
  for (const auto& p : values) {
    const p3d copy(p.x, p.y, p.z);
    const auto it = counts.find(copy);
    check(points.find(copy) != points.end() && it != counts.end() && it->second == ++i, label);
    check(hash_value(copy) == hash_value(p) && hash_value(p) == std::hash<p3d>{}(p), label);
    check(points.erase(copy) == 1 && counts.erase(copy) == 1, label);
    check(points.find(copy) == points.end() && counts.find(copy) == counts.end(), label);
  }
  check(points.empty() && counts.empty(), label);
}

void hashing() {
  static_assert(same_as<decltype(hash_value(p3d())), size_t>);
  static_assert(noexcept(hash_value(declval<const p3d&>())));
  static_assert(noexcept(std::hash<p3d>{}(declval<const p3d&>())));
  hash_containers<unordered_set<p3d>, unordered_map<p3d,ll>>("standard hash containers");
#if POINT3D_TEST_BOOST_HASH
  hash_containers<boost::unordered_set<p3d>, boost::unordered_map<p3d,ll>>("Boost hash containers");
  for (const auto& p : {p3d(-3, 2, 0), p3d(2, -3, 0), p3d(lo, hi, lo), p3d(hi, lo, hi)}) {
    check(boost::hash<p3d>{}(p) == std::hash<p3d>{}(p), "Boost and standard hash values");
  }
  cout << "point3d: standard and Boost hash checks passed\n";
#else
  cout << "point3d: standard hash checks passed; Boost headers unavailable\n";
#endif
}

void random_identities() {
  mt19937_64 rng(seed);
  uniform_int_distribution<ll> coordinate(-1000, 1000);
  auto point = [&] { return p3d{coordinate(rng), coordinate(rng), coordinate(rng)}; };

  for (trial = 0; trial < 2000; ++trial) {
    const p3d p = point(), q = point(), offset = point();
    const ll dx = p.x - q.x, dy = p.y - q.y, dz = p.z - q.z;
    const ll d1 = abs(dx) + abs(dy) + abs(dz), d2 = dx*dx + dy*dy + dz*dz, di = max({abs(dx), abs(dy), abs(dz)});
    check(dist_l1(p, q) == d1 && dist_l1(q, p) == d1 &&
          dist_l2_sq(p, q) == d2 && dist_l2_sq(q, p) == d2 &&
          dist_linf(p, q) == di && dist_linf(q, p) == di, "distance formulas and symmetry");
    check(dist_l1(p + offset, q + offset) == d1 && dist_l2_sq(p + offset, q + offset) == d2 &&
          dist_linf(p + offset, q + offset) == di, "translation invariance");
    const auto c = cross(p, q);
    check(dot(c, p) == 0 && dot(c, q) == 0 && cross(q, p) == -c && dot(p, q) == dot(q, p),
          "product symmetries and orthogonality");

    const ll k = coordinate(rng), l = coordinate(rng);
    for (size_t axis = 0; axis < 3; ++axis) {
      const auto axial = component[axis], u = component[(axis + 1) % 3], v = component[(axis + 2) % 3];
      const auto turn = quarter_turn[axis];
      const p3d r = turn(p, k);
      check(r.*axial == p.*axial && turn(r, l) == turn(p, k + l), "quarter-turn axis and composition");
      check(norm_l1(r) == norm_l1(p) && norm_l2_sq(r) == norm_l2_sq(p) && norm_linf(r) == norm_linf(p),
            "quarter-turn preserves norms");

      const auto transform = eighth_turn[axis];
      const p3d a = transform(p), b = transform(q);
      const auto planar_sq = [&](p3d t) { return t.*u * t.*u + t.*v * t.*v; };
      check(a.*axial == p.*axial && planar_sq(a) == 2 * planar_sq(p), "45-degree plane squared norm");
      p3d twice = 2 * turn(p, 1);
      twice.*axial = p.*axial;
      check(transform(a) == twice, "two 45-degree transforms");
      check(abs(p.*u - q.*u) + abs(p.*v - q.*v) == max(abs(a.*u - b.*u), abs(a.*v - b.*v)),
            "45-degree plane L1 and L-infinity equivalence");
    }
  }
  trial = -1;
}

#if POINT3D_TEST_CPP_INT
using boost::multiprecision::cpp_int;
using WidePoint = array<cpp_int, 3>;

bool fits(const cpp_int& value) {
  return value >= lo && value <= hi;
}

void compare_if_fits(const cpp_int& expected, auto calculate, string_view label) {
  if (fits(expected)) check(calculate() == expected.convert_to<ll>(), label);
}

void compare_if_fits(const WidePoint& expected, auto calculate, string_view label) {
  if (ranges::all_of(expected, fits)) {
    check(calculate() == p3d(expected[0].convert_to<ll>(), expected[1].convert_to<ll>(),
                             expected[2].convert_to<ll>()), label);
  }
}

void check_wide_norms(const WidePoint& reference, auto l1, auto squared, auto linf) {
  cpp_int sum = 0, square_sum = 0, largest = 0;
  for (const auto& value : reference) {
    const cpp_int magnitude = abs(value);
    sum += magnitude;
    square_sum += value * value;
    largest = max(largest, magnitude);
  }
  compare_if_fits(sum, l1, "wide L1 reference");
  compare_if_fits(square_sum, squared, "wide squared length reference");
  compare_if_fits(largest, linf, "wide L-infinity reference");
}

void random_wide_reference() {
  mt19937_64 rng(seed);
  const array<ll, 15> edge = {lo, lo + 1, lo + 2, -3037000500LL, -2147483648LL,
      -2, -1, 0, 1, 2, 2147483647LL, 3037000499LL, hi - 2, hi - 1, hi};
  auto coordinate = [&]() -> ll {
    const uint64_t bits = rng();
    return bits % 4 == 0 ? bit_cast<ll>(bits) : edge[rng() % edge.size()];
  };
  for (trial = 0; trial < 6000; ++trial) {
    p3d p{coordinate(), coordinate(), coordinate()}, q{coordinate(), coordinate(), coordinate()};
    switch (trial % 6) {
      case 0: q = p; break;
      case 1: q = {0, 0, 1}; break;
      case 2: q = {p.x, p.y, p.z == lo ? lo + 1 : p.z - 1}; break;
      case 3: p.y = p.x; q.y = q.x == lo ? hi : -q.x; break;
    }
    const WidePoint a{p.x, p.y, p.z}, b{q.x, q.y, q.z};
    compare_if_fits(a[0]*b[0] + a[1]*b[1] + a[2]*b[2], [&] { return dot(p, q); }, "wide dot reference");
    const WidePoint c{a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0]};
    compare_if_fits(c, [&] { return cross(p, q); }, "wide cross reference");
    check_wide_norms(a, [&] { return norm_l1(p); }, [&] { return norm_l2_sq(p); }, [&] { return norm_linf(p); });
    const WidePoint delta{a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    check_wide_norms(delta, [&] { return dist_l1(p, q); }, [&] { return dist_l2_sq(p, q); },
                     [&] { return dist_linf(p, q); });

    const ll k = coordinate();
    const cpp_int turns = (cpp_int(k) % 4 + 4) % 4;
    for (size_t axis = 0; axis < 3; ++axis) {
      const size_t u = (axis + 1) % 3, v = (axis + 2) % 3;
      WidePoint r = a;
      for (int step = 0; step < turns.convert_to<int>(); ++step) {
        cpp_int previous_u = r[u];
        r[u] = -r[v];
        r[v] = previous_u;
      }
      compare_if_fits(r, [&] { return quarter_turn[axis](p, k); }, "wide 90-degree reference");
      r[u] = a[u] - a[v];
      r[v] = a[u] + a[v];
      compare_if_fits(r, [&] { return eighth_turn[axis](p); }, "wide 45-degree reference");
    }
  }
  trial = -1;
  cout << "point3d: multiprecision reference checks passed\n";
}
#else
void random_wide_reference() {
  cout << "point3d: multiprecision reference skipped; Boost header unavailable\n";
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

void overflow_assertions() {
  const struct {
    const char* message;
    void (*run)();
  } cases[] = {
    {"Point3D::operator+: x overflow", [] { (void)(p3d(hi, 0, 0) + p3d(1, 0, 0)); }},
    {"Point3D::operator+: y overflow", [] { (void)(p3d(0, lo, 0) + p3d(0, -1, 0)); }},
    {"Point3D::operator+: z overflow", [] { (void)(p3d(0, 0, hi) + p3d(0, 0, 1)); }},
    {"Point3D::operator-: x overflow", [] { (void)(p3d(lo, 0, 0) - p3d(1, 0, 0)); }},
    {"Point3D::operator-: y overflow", [] { (void)(p3d(0, hi, 0) - p3d(0, -1, 0)); }},
    {"Point3D::operator-: z overflow", [] { (void)(p3d(0, 0, lo) - p3d(0, 0, 1)); }},
    {"Point3D::operator- (unary): x overflow", [] { (void)-p3d(lo, 0, 0); }},
    {"Point3D::operator- (unary): y overflow", [] { (void)-p3d(0, lo, 0); }},
    {"Point3D::operator- (unary): z overflow", [] { (void)-p3d(0, 0, lo); }},
    {"Point3D::operator+=: x overflow", [] { p3d p(hi, 0, 0); p += p; }},
    {"Point3D::operator+=: y overflow", [] { p3d p(2, lo, 0); p += {3, -1, 0}; }},
    {"Point3D::operator+=: z overflow", [] { p3d p(2, 3, hi); p += {4, 5, 1}; }},
    {"Point3D::operator-=: x overflow", [] { p3d p(lo, 0, 0); p -= {1, 0, 0}; }},
    {"Point3D::operator-=: y overflow", [] { p3d p(2, lo, 0); p -= {1, 1, 0}; }},
    {"Point3D::operator-=: z overflow", [] { p3d p(2, 3, hi); p -= {1, 2, -1}; }},
    {"Point3D::operator*: x overflow", [] { (void)(p3d(hi, 0, 0) * 2); }},
    {"Point3D::operator*: y overflow", [] { (void)(-1 * p3d(0, lo, 0)); }},
    {"Point3D::operator*: z overflow", [] { (void)(p3d(0, 0, lo) * -1); }},
    {"Point3D::operator*=: x overflow", [] { p3d p(lo, 0, 0); p *= lo; }},
    {"Point3D::operator*=: y overflow", [] { p3d p(2, lo, 0); p *= -1; }},
    {"Point3D::operator*=: z overflow", [] { p3d p(2, 3, hi); p *= 2; }},
    {"Point3D::dot: result overflow", [] { (void)dot({hi, 1, 0}, {1, 1, 0}); }},
    {"Point3D::dot: result overflow", [] { (void)dot({lo, 0, -1}, {1, 0, 1}); }},
    {"Point3D::dot: result overflow", [] { (void)dot({lo, lo, lo}, {lo, lo, lo}); }},
    {"Point3D::dot: result overflow", [] { (void)dot({lo, lo, lo}, {hi, hi, hi}); }},
    {"Point3D::cross: x overflow", [] { (void)cross({0, hi, 0}, {0, 0, 2}); }},
    {"Point3D::cross: y overflow", [] { (void)cross({lo, 0, 0}, {0, 0, 1}); }},
    {"Point3D::cross: z overflow", [] { (void)cross({0, lo, 0}, {-2, 0, 0}); }},
    {"Point3D::norm_l1: result overflow", [] { (void)norm_l1({hi - 1, 1, 1}); }},
    {"Point3D::norm_l1: result overflow", [] { (void)norm_l1({0, 0, lo}); }},
    {"Point3D::norm_l2_sq: result overflow", [] { (void)norm_l2_sq({lo, lo, lo}); }},
    {"Point3D::norm_l2_sq: result overflow", [] { (void)norm_l2_sq({2147483647LL, 2147483648LL, 65536LL}); }},
    {"Point3D::norm_linf: result overflow", [] { (void)norm_linf({hi, 0, lo}); }},
    {"Point3D::dist_l1: result overflow", [] { (void)dist_l1({lo, 0, 0}, {-1, 1, 0}); }},
    {"Point3D::dist_l2_sq: result overflow", [] { (void)dist_l2_sq({lo, 0, 0}, {hi, 0, 0}); }},
    {"Point3D::dist_l2_sq: result overflow", [] { (void)dist_l2_sq({0, 0, lo}, {0, 0, hi}); }},
    {"Point3D::dist_l2_sq: result overflow", [] { (void)dist_l2_sq({lo, lo, lo}, {hi, hi, hi}); }},
    {"Point3D::dist_l2_sq: result overflow", [] { (void)dist_l2_sq({0, 0, 0}, {2147483647LL, 2147483648LL, 65536LL}); }},
    {"Point3D::dist_linf: result overflow", [] { (void)dist_linf({0, 0, lo}, {0, 0, hi}); }},
    {"Point3D::rot90_x: y overflow", [] { (void)rot90_x({0, 0, lo}); }},
    {"Point3D::rot90_x: z overflow", [] { (void)rot90_x({0, lo, 0}, -1); }},
    {"Point3D::rot90_y: x overflow", [] { (void)rot90_y({0, 0, lo}, -1); }},
    {"Point3D::rot90_y: z overflow", [] { (void)rot90_y({lo, 0, 0}); }},
    {"Point3D::rot90_z: x overflow", [] { (void)rot90_z({0, lo, 0}); }},
    {"Point3D::rot90_z: y overflow", [] { (void)rot90_z({lo, 0, 0}, -1); }},
    {"Point3D::rot45_x: y overflow", [] { (void)rot45_x({0, hi, -1}); }},
    {"Point3D::rot45_x: z overflow", [] { (void)rot45_x({0, lo, -1}); }},
    {"Point3D::rot45_y: x overflow", [] { (void)rot45_y({hi, 0, 1}); }},
    {"Point3D::rot45_y: z overflow", [] { (void)rot45_y({lo, 0, 0}); }},
    {"Point3D::rot45_z: x overflow", [] { (void)rot45_z({lo, 1, 0}); }},
    {"Point3D::rot45_z: y overflow", [] { (void)rot45_z({hi, 1, 0}); }},
  };
  cout.flush();
  for (const auto& test : cases) expect_overflow(test.message, test.run);
  cout << "point3d: " << size(cases) << " assertion cases passed\n";
}
#else
void overflow_assertions() {
  cout << "point3d: assertions skipped under NDEBUG\n";
}
#endif

} // namespace

int main() {
  basic_operations();
  overloaded_geometry();
  debug_output();
  geometry_and_rotation();
  boundaries();
  hashing();
  random_identities();
  random_wide_reference();
  overflow_assertions();
  cout << "point3d: all checks passed\n";
}
