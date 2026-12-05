#include <Library/io/io.hpp>
#include <Library/geometry/point2d.hpp>
#include <Library/io/debug.hpp>

#if __has_include(<boost/unordered_set.hpp>) && __has_include(<boost/unordered_map.hpp>)
#include <boost/unordered_set.hpp>
#include <boost/unordered_map.hpp>
#define POINT2D_TEST_BOOST_HASH 1
#else
#define POINT2D_TEST_BOOST_HASH 0
#endif

#if __has_include(<boost/multiprecision/cpp_int.hpp>)
#include <boost/multiprecision/cpp_int.hpp>
#define POINT2D_TEST_CPP_INT 1
#else
#define POINT2D_TEST_CPP_INT 0
#endif

#ifndef NDEBUG
#include <csignal>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

constexpr ll lo = numeric_limits<ll>::min(), hi = numeric_limits<ll>::max();
constexpr ull seed = 0x2d63a17;
int trial = -1;

void check(bool ok, string_view label) {
  if (ok) return;
  cerr << "point2d: " << label;
  if (trial >= 0) cerr << " (seed " << seed << ", trial " << trial << ')';
  cerr << '\n';
  exit(1);
}

void basic_operations() {
  static_assert(same_as<point2d, Point2D>);
  static_assert(std::is_same_v<p2d,Point2D>);
  static_assert(same_as<decltype(Point2D::x), ll> && same_as<decltype(Point2D::y), ll>);
  static_assert(three_way_comparable<Point2D, strong_ordering>);

  check(Point2D() == Point2D(0, 0), "default point");
  const point2d p(3, -5), q(-6, 7);
  check(p.x == 3 && p.y == -5, "explicit coordinates");
  check(p + q == point2d(-3, 2) && p - q == point2d(9, -12), "sum and difference");
  check(-p == point2d(-3, 5), "unary minus");
  check(p * -3 == point2d(-9, 15) && -3 * p == p * -3, "both scalar orders");
  check(p * 0 == point2d() && 0 * p == point2d(), "zero scalar");

  point2d r = p;
  check(&(r += q) == &r && r == p + q, "addition assignment");
  check(&(r -= q) == &r && r == p, "subtraction assignment");
  check(&(r *= -3) == &r && r == p * -3, "multiplication assignment");
  check(&(r += r) == &r && r == p * -6, "self addition");
  check(&(r -= r) == &r && r == point2d(), "self subtraction");
  r = {lo, hi};
  r -= r;
  check(r == point2d(), "extreme self subtraction");
  r = {lo, hi};
  r *= 0;
  check(r == point2d(), "extreme zero assignment");

  check(q < p && q <= p && p <= p && p > q && p >= q && p >= p && p != q && p == p,
        "relational operators");
  vc<point2d> points = {{1, -4}, {0, 2}, {1, -5}, {0, 1}, {0, 2}};
  sort(points.begin(), points.end());
  check(points == vc<point2d>{{0, 1}, {0, 2}, {0, 2}, {1, -5}, {1, -4}}, "lexicographic sort");

  auto [x, y] = p;
  x = 99;
  check(x == 99 && y == -5 && p.x == 3, "structured binding by value");
  auto& [rx, ry] = r;
  rx = 11;
  ry = -10;
  const auto& [cx, cy] = r;
  check(r == point2d(11, -10) && &cx == &r.x && &cy == &r.y, "structured binding by reference");

  istringstream in("-3 4 5 -6 -7 8");
  point2d input;
  vc<point2d> values(2);
  check(&(in >> input) == &in && input == point2d(-3, 4), "istream");
  check(bool(in >> values) && values == vc<point2d>{{5, -6}, {-7, 8}}, "vector input");
  ostringstream out;
  check(&(out << input) == &out && out.str() == "-3 4", "ostream");
  ostringstream shown;
  auto* original_buf = cout.rdbuf(shown.rdbuf());
  show(input);
  cout.rdbuf(original_buf);
  check(shown.str() == "-3 4\n", "show");
}

string capture_debug(auto emit) {
  ostringstream output;
  auto* original = cerr.rdbuf(output.rdbuf());
  emit();
  cerr.rdbuf(original);
  return output.str();
}

void debug_output() {
  const point2d p(-3, 4), q(5, -2), origin, extreme(lo, hi);
  static_assert(same_as<decltype(p.debug_view()), pair<ll,ll>>);
  check(origin.debug_view() == pair{0LL, 0LL}, "debug_view of origin");
  check(p.debug_view() == pair{-3LL, 4LL} && q.debug_view() == pair{5LL, -2LL}, "debug_view of const points");
  check(extreme.debug_view() == pair{lo, hi}, "debug_view at limits");

  const string points = capture_debug([&] {
    debug(p);
    dbg(p);
    dbg(p+q);
    debug(origin);
    debug(extreme);
  });
#ifdef LOCAL
  check(points == "(-3, 4)\n[p] = (-3, 4)\n[p+q] = (2, 2)\n(0, 0)\n"
                  "(-9223372036854775808, 9223372036854775807)\n", "point debug output");

  const auto expect_debug = [](string_view label, auto emit, string_view expected,
                               string_view reversed = {}) {
    const string actual = capture_debug(emit);
    if (actual != expected && (reversed.empty() || actual != reversed)) {
      cerr << "point2d: unexpected debug output " << quoted(actual) << '\n';
      check(false, label);
    }
  };
  expect_debug("ordered containers", [&] {
    const vector<point2d> v{origin, p};
    const set<point2d> st{origin, p};
    const map<point2d, point2d> mp{{p, origin}, {origin, p}};
    debug(v);
    dbg(v);
    debug(st);
    dbg(st);
    debug(mp);
    dbg(mp);
  }, "(0, 0) (-3, 4) \n[v] = [(0, 0), (-3, 4)]\n"
     "(-3, 4) (0, 0) \n[st] = [(-3, 4), (0, 0)]\n"
     "((-3, 4),(0, 0)) ((0, 0),(-3, 4)) \n[mp] = [((-3, 4), (0, 0)), ((0, 0), (-3, 4))]\n");

  const unordered_set<point2d> st{p, origin};
  const unordered_map<point2d, ll> mp{{p, 7}, {origin, 9}};
  expect_debug("debug standard unordered_set", [&] { debug(st); },
               "(-3, 4) (0, 0) \n", "(0, 0) (-3, 4) \n");
  expect_debug("dbg standard unordered_set", [&] { dbg(st); },
               "[st] = [(-3, 4), (0, 0)]\n", "[st] = [(0, 0), (-3, 4)]\n");
  expect_debug("debug standard unordered_map", [&] { debug(mp); },
               "((-3, 4),7) ((0, 0),9) \n", "((0, 0),9) ((-3, 4),7) \n");
  expect_debug("dbg standard unordered_map", [&] { dbg(mp); },
               "[mp] = [((-3, 4), 7), ((0, 0), 9)]\n", "[mp] = [((0, 0), 9), ((-3, 4), 7)]\n");

#if POINT2D_TEST_BOOST_HASH
  const boost::unordered_set<point2d> bst{p, origin};
  const boost::unordered_map<point2d, ll> bmp{{p, 7}, {origin, 9}};
  expect_debug("debug Boost unordered_set", [&] { debug(bst); },
               "[(-3, 4), (0, 0)]\n", "[(0, 0), (-3, 4)]\n");
  expect_debug("dbg Boost unordered_set", [&] { dbg(bst); },
               "[bst] = [(-3, 4), (0, 0)]\n", "[bst] = [(0, 0), (-3, 4)]\n");
  expect_debug("debug Boost unordered_map", [&] { debug(bmp); },
               "[((-3, 4), 7), ((0, 0), 9)]\n", "[((0, 0), 9), ((-3, 4), 7)]\n");
  expect_debug("dbg Boost unordered_map", [&] { dbg(bmp); },
               "[bmp] = [((-3, 4), 7), ((0, 0), 9)]\n", "[bmp] = [((0, 0), 9), ((-3, 4), 7)]\n");
#endif
#else
  check(points.empty(), "non-LOCAL debug output is empty");
  int evaluations = 0;
  const string output = capture_debug([&] {
    debug(++evaluations);
    dbg(++evaluations);
  });
  check(output.empty() && evaluations == 0, "non-LOCAL debug arguments are not evaluated");
#endif
}

void geometry_and_rotation() {
  const point2d p(-3, 4), q(5, -2), o;
  check(dot(p, q) == -23 && dot(q, p) == -23, "dot product");
  check(cross(p, q) == -14 && cross(q, p) == 14, "cross product");
  check(dot(o, p) == 0 && cross(p, o) == 0, "products with origin");
  check(norm_l1(p) == 7 && norm_l2_sq(p) == 25 && norm_linf(p) == 4, "norms");
  check(norm_l1(o) == 0 && norm_l2_sq(o) == 0 && norm_linf(o) == 0, "origin norms");
  check(dist_l1(p, q) == 14 && dist_l2_sq(p, q) == 100 && dist_linf(p, q) == 8, "distances");
  check(dist_l1(p, p) == 0 && dist_l2_sq(p, p) == 0 && dist_linf(p, p) == 0, "same point");

  check(rot90(p) == point2d(-4, -3), "default quarter-turn");
  const array<point2d, 4> turns = {p, point2d(-4, -3), point2d(3, -4), point2d(4, 3)};
  for (int k = 0; k < 4; ++k) {
    check(rot90(p, k) == turns[k] && rot90(p, k - 4) == turns[k], "four quarter-turns");
  }
  check(rot90(p, lo) == turns[0] && rot90(p, lo + 1) == turns[1] &&
        rot90(p, hi) == turns[3], "extreme quarter-turn counts");
  check(rot45(p) == point2d(-7, 1) && rot45(o) == o, "45-degree transform");

  check(ccw(o, {1, 0}, {1, 1}) && !ccw(o, {1, 1}, {1, 0}), "orientation");
  check(!ccw(o, {1, 1}, {3, 3}) && !ccw(o, {1, 1}, {1, 1}) &&
        !ccw(o, o, p) && !ccw(o, p, o), "collinear and duplicate points");
  check(half_plane(o) == 0 && half_plane({1, 0}) == 0 && half_plane({-1, 0}) == 1 &&
        half_plane({lo, 1}) == 0 && half_plane({hi, -1}) == 1, "half planes");

  const vc<point2d> ordered = {{0, 0}, {1, 0}, {hi, 0}, {hi, 1}, {1, 1}, {hi, hi},
      {0, 1}, {0, hi}, {-1, 1}, {-1, 0}, {lo, 0}, {-1, -1}, {lo, lo},
      {0, -1}, {0, lo}, {1, -1}, {hi, -1}};
  auto shuffled = ordered;
  shuffled.insert(shuffled.end(), ordered.begin(), ordered.end());
  mt19937_64 rng(seed);
  shuffle(shuffled.begin(), shuffled.end(), rng);
  sort(shuffled.begin(), shuffled.end(), arg_less);
  check(shuffled.size() == 2 * ordered.size(), "angular sort size");
  for (size_t i = 0; i < ordered.size(); ++i) {
    check(shuffled[2 * i] == ordered[i] && shuffled[2 * i + 1] == ordered[i], "angular sort");
    for (size_t j = 0; j < ordered.size(); ++j) {
      check(arg_less(ordered[i], ordered[j]) == (i < j), "strict weak ordering of angles");
    }
  }
}

void boundaries() {
  const point2d p(lo, hi), q(hi, lo), o;
  check(point2d(lo + 1, hi - 1) + point2d(-1, 1) == p, "sum at limits");
  check(point2d(lo + 1, hi - 1) - point2d(1, -1) == p, "difference at limits");
  check(-point2d(-hi, hi) == point2d(hi, -hi), "unary minus near limits");
  check(point2d(1, 0) * lo == point2d(lo, 0) && hi * point2d(0, 1) == point2d(0, hi),
        "scalar products at limits");
  point2d r(lo + 1, hi - 1);
  r += point2d(-1, 1);
  check(r == p, "addition assignment at limits");
  r -= point2d(0, hi);
  r *= 1;
  check(r == point2d(lo, 0), "subtraction and multiplication assignment at limits");

  check(dot(p, {1, 0}) == lo && dot(p, {0, 1}) == hi, "dot at limits");
  check(dot({hi, hi}, {hi, -hi + 1}) == hi && dot({lo, lo}, {hi, -hi}) == 0,
        "dot product with cancellation");
  check(cross(p, {0, 1}) == lo && cross(p, {-1, 0}) == hi, "cross at limits");
  check(cross({hi, hi}, {hi - 1, hi}) == hi && cross({lo, lo}, {hi, hi}) == 0,
        "cross product with cancellation");

  constexpr ll square_root = 3037000499LL;
  check(norm_l1({hi - 1, -1}) == hi && norm_linf({hi, -hi}) == hi, "norms at upper limit");
  check(norm_l2_sq({-square_root, 0}) == 9223372030926249001LL, "large squared norm");
  check(dist_l1(p, {-1, hi}) == hi && dist_linf(q, {hi, -1}) == hi, "distances at upper limit");
  check(dist_l2_sq(p, {lo + square_root, hi}) == 9223372030926249001LL, "large squared distance");
  check(dist_l1(p, p) == 0 && dist_l2_sq(p, p) == 0 && dist_linf(p, p) == 0,
        "extreme point to itself");

  check(rot90(p, 0) == p && rot90(p, 1) == point2d(-hi, lo) &&
        rot90(q, -1) == point2d(lo, -hi), "safe quarter-turns with minimum coordinate");
  check(rot45({lo, 0}) == point2d(lo, lo) && rot45({0, -hi}) == point2d(hi, -hi),
        "45-degree transform at limits");

  check(ccw({lo, lo}, q, p) && !ccw({lo, lo}, p, q), "orientation at opposite corners");
  check(ccw({lo, lo}, {hi, hi - 1}, {hi - 1, hi}) &&
        !ccw({lo, lo}, {hi - 1, hi}, {hi, hi - 1}), "orientation with large positive products");
  check(ccw({lo, hi}, {hi - 1, lo}, {hi, lo}) &&
        !ccw({lo, hi}, {hi, lo}, {hi - 1, lo}), "orientation with large negative products");
  check(!ccw({lo, lo}, {hi, hi}, o) && !ccw({lo, lo}, {hi, hi}, {hi, hi}),
        "extreme collinear orientation");
  check(arg_less(q, {hi, -hi}) && arg_less({-1, -1}, {lo, lo}) &&
        arg_less({hi, 1}, {-1, hi}) && !arg_less({lo, lo}, {lo, lo}), "extreme angular order");
}

template<class Set, class Map>
void hash_containers(string_view label) {
  Set points;
  Map counts;
  const vc<point2d> values = {{-3, 2}, {2, -3}, {lo, hi}, {hi, lo}, {lo, lo}, {hi, hi}};
  ll i = 0;
  for (const auto& point : values) {
    check(points.insert(point).second && counts.emplace(point, ++i).second, label);
  }
  check(!points.insert({-3, 2}).second && !counts.emplace(point2d(-3, 2), -1).second, label);
  check(points.size() == values.size() && counts.size() == values.size(), label);
  i = 0;
  for (const auto& point : values) {
    const point2d copy(point.x, point.y);
    const auto it = counts.find(copy);
    check(points.find(copy) != points.end() && it != counts.end() && it->second == ++i, label);
    check(hash_value(copy) == hash_value(point) && hash_value(point) == hash<point2d>{}(point), label);
    check(points.erase(copy) == 1 && counts.erase(copy) == 1, label);
    check(points.find(copy) == points.end() && counts.find(copy) == counts.end(), label);
  }
  check(points.empty() && counts.empty(), label);
}

void hashing() {
  static_assert(same_as<decltype(hash_value(point2d())), size_t>);
  static_assert(noexcept(hash_value(declval<const point2d&>())));
  static_assert(noexcept(hash<point2d>{}(declval<const point2d&>())));
  hash_containers<unordered_set<point2d>, unordered_map<point2d, ll>>("standard hash containers");
#if POINT2D_TEST_BOOST_HASH
  hash_containers<boost::unordered_set<point2d>, boost::unordered_map<point2d, ll>>("Boost hash containers");
  for (const auto& point : {point2d(-3, 2), point2d(lo, hi), point2d(hi, lo)}) {
    check(boost::hash<point2d>{}(point) == hash<point2d>{}(point), "Boost and standard hash values");
  }
  cout << "point2d: standard and Boost hash checks passed\n";
#else
  cout << "point2d: standard hash checks passed; Boost headers unavailable\n";
#endif
}

void random_identities() {
  mt19937_64 rng(seed);
  uniform_int_distribution<ll> coordinate(-1000000, 1000000);
  for (trial = 0; trial < 2000; ++trial) {
    const point2d p{coordinate(rng), coordinate(rng)}, q{coordinate(rng), coordinate(rng)};
    const point2d offset{coordinate(rng), coordinate(rng)};
    const ll dx = p.x - q.x, dy = p.y - q.y;
    const ll d1 = abs(dx) + abs(dy), d2 = dx * dx + dy * dy, di = max(abs(dx), abs(dy));
    check(dist_l1(p, q) == d1 && dist_l1(q, p) == d1 &&
          dist_l2_sq(p, q) == d2 && dist_l2_sq(q, p) == d2 &&
          dist_linf(p, q) == di && dist_linf(q, p) == di, "distance formulas and symmetry");
    check(dist_l1(p + offset, q + offset) == d1 && dist_l2_sq(p + offset, q + offset) == d2 &&
          dist_linf(p + offset, q + offset) == di, "translation invariance");
    const auto r = rot90(p, trial);
    check(norm_l1(r) == norm_l1(p) && norm_l2_sq(r) == norm_l2_sq(p) &&
          norm_linf(r) == norm_linf(p), "quarter-turn preserves norms");
    check(rot45(rot45(p)) == 2 * rot90(p), "two 45-degree transforms");
    check(dist_linf(rot45(p), rot45(q)) == d1, "45-degree transform of Manhattan distance");
  }
  trial = -1;
}

#if POINT2D_TEST_CPP_INT
using boost::multiprecision::cpp_int;

template<class Calculate>
void compare_if_fits(const cpp_int& expected, Calculate calculate, const char* label) {
  if (expected >= lo && expected <= hi) check(calculate() == expected.convert_to<ll>(), label);
}

int angle_quadrant(const point2d& p) {
  if (p == point2d()) return -1;
  if (p.x > 0 && p.y >= 0) return 0;
  if (p.x <= 0 && p.y > 0) return 1;
  if (p.x < 0 && p.y <= 0) return 2;
  return 3;
}

bool reference_arg_less(const point2d& p, const point2d& q) {
  const int a = angle_quadrant(p), b = angle_quadrant(q);
  if (a != b) return a < b;
  const cpp_int px = p.x, py = p.y, qx = q.x, qy = q.y;
  if (px * qy != py * qx) return px * qy > py * qx;
  return px * px + py * py < qx * qx + qy * qy;
}

void random_wide_reference() {
  mt19937_64 rng(seed);
  const array<ll, 15> edge = {lo, lo + 1, lo + 2, -3037000500LL, -2147483648LL,
      -2, -1, 0, 1, 2, 2147483647LL, 3037000499LL, hi - 2, hi - 1, hi};
  auto coordinate = [&]() -> ll {
    const uint64_t bits = rng();
    return bits % 4 == 0 ? bit_cast<ll>(bits) : edge[rng() % edge.size()];
  };
  for (trial = 0; trial < 5000; ++trial) {
    const point2d p{coordinate(), coordinate()}, q{coordinate(), coordinate()};
    const point2d r{coordinate(), coordinate()};
    const cpp_int px = p.x, py = p.y, qx = q.x, qy = q.y, rx = r.x, ry = r.y;
    const cpp_int dx = px - qx, dy = py - qy;
    const cpp_int ax = abs(dx), ay = abs(dy), apx = abs(px), apy = abs(py);
    compare_if_fits(px * qx + py * qy, [&] { return dot(p, q); }, "wide dot reference");
    compare_if_fits(px * qy - py * qx, [&] { return cross(p, q); }, "wide cross reference");
    compare_if_fits(apx + apy, [&] { return norm_l1(p); }, "wide L1 norm reference");
    compare_if_fits(px * px + py * py, [&] { return norm_l2_sq(p); }, "wide squared norm reference");
    compare_if_fits(max(apx, apy), [&] { return norm_linf(p); }, "wide L-infinity norm reference");
    compare_if_fits(ax + ay, [&] { return dist_l1(p, q); }, "wide L1 distance reference");
    compare_if_fits(dx * dx + dy * dy, [&] { return dist_l2_sq(p, q); }, "wide squared distance reference");
    compare_if_fits(max(ax, ay), [&] { return dist_linf(p, q); }, "wide L-infinity distance reference");

    const cpp_int det = (qx - px) * (ry - py) - (qy - py) * (rx - px);
    check(ccw(p, q, r) == (det > 0) && ccw(p, r, q) == (det < 0), "wide orientation reference");
    const bool pq = arg_less(p, q), qr = arg_less(q, r), pr = arg_less(p, r);
    check(pq == reference_arg_less(p, q) && qr == reference_arg_less(q, r) &&
          pr == reference_arg_less(p, r), "wide angular order reference");
    check(!(pq && qr) || pr, "angular order transitivity");
  }
  trial = -1;
  cout << "point2d: multiprecision reference checks passed\n";
}
#else
void random_wide_reference() {
  cout << "point2d: multiprecision reference skipped; Boost header unavailable\n";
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
    {"Point2D::operator+: x overflow", [] { (void)(point2d(hi, 0) + point2d(1, 0)); }},
    {"Point2D::operator+: y overflow", [] { (void)(point2d(0, lo) + point2d(0, -1)); }},
    {"Point2D::operator-: x overflow", [] { (void)(point2d(lo, 0) - point2d(1, 0)); }},
    {"Point2D::operator-: y overflow", [] { (void)(point2d(0, hi) - point2d(0, -1)); }},
    {"Point2D::operator- (unary): x overflow", [] { (void)-point2d(lo, 0); }},
    {"Point2D::operator- (unary): y overflow", [] { (void)-point2d(0, lo); }},
    {"Point2D::operator+=: x overflow", [] { point2d p(hi, 0); p += p; }},
    {"Point2D::operator+=: y overflow", [] { point2d p(4, lo); p += {5, -1}; }},
    {"Point2D::operator-=: x overflow", [] { point2d p(lo, 4); p -= {1, 4}; }},
    {"Point2D::operator-=: y overflow", [] { point2d p(4, hi); p -= {4, -1}; }},
    {"Point2D::operator*: x overflow", [] { (void)(point2d(hi, 0) * 2); }},
    {"Point2D::operator*: y overflow", [] { (void)(-1 * point2d(0, lo)); }},
    {"Point2D::operator*=: x overflow", [] { point2d p(lo, 0); p *= lo; }},
    {"Point2D::operator*=: y overflow", [] { point2d p(4, lo); p *= -1; }},
    {"Point2D::dot: result overflow", [] { (void)dot({hi, 1}, {1, 1}); }},
    {"Point2D::dot: result overflow", [] { (void)dot({lo, -1}, {1, 1}); }},
    {"Point2D::dot: result overflow", [] { (void)dot({lo, lo}, {lo, lo}); }},
    {"Point2D::cross: result overflow", [] { (void)cross({hi, 1}, {-1, 1}); }},
    {"Point2D::cross: result overflow", [] { (void)cross({lo, 1}, {1, 1}); }},
    {"Point2D::norm_l1: result overflow", [] { (void)norm_l1({hi, 1}); }},
    {"Point2D::norm_l1: result overflow", [] { (void)norm_l1({lo, 0}); }},
    {"Point2D::norm_l2_sq: result overflow", [] { (void)norm_l2_sq({3037000500LL, 0}); }},
    {"Point2D::norm_l2_sq: result overflow", [] { (void)norm_l2_sq({2147483648LL, 2147483648LL}); }},
    {"Point2D::norm_l2_sq: result overflow", [] { (void)norm_l2_sq({lo, lo}); }},
    {"Point2D::norm_linf: result overflow", [] { (void)norm_linf({0, lo}); }},
    {"Point2D::dist_l1: result overflow", [] { (void)dist_l1({lo, 0}, {-1, 1}); }},
    {"Point2D::dist_l1: result overflow", [] { (void)dist_l1({lo, lo}, {hi, hi}); }},
    {"Point2D::dist_l2_sq: result overflow", [] { (void)dist_l2_sq({lo, 0}, {hi, 0}); }},
    {"Point2D::dist_l2_sq: result overflow", [] { (void)dist_l2_sq({lo, lo}, {hi, hi}); }},
    {"Point2D::dist_l2_sq: result overflow", [] { (void)dist_l2_sq({lo, hi}, {lo + 2147483648LL, hi - 2147483648LL}); }},
    {"Point2D::dist_linf: result overflow", [] { (void)dist_linf({0, lo}, {0, hi}); }},
    {"Point2D::rot90: x overflow", [] { (void)rot90({0, lo}); }},
    {"Point2D::rot90: y overflow", [] { (void)rot90({lo, 0}, -1); }},
    {"Point2D::rot45: x overflow", [] { (void)rot45({hi, -1}); }},
    {"Point2D::rot45: y overflow", [] { (void)rot45({lo, -1}); }},
  };
  cout.flush();
  for (const auto& test : cases) expect_overflow(test.message, test.run);
  cout << "point2d: " << size(cases) << " assertion cases passed\n";
}
#else
void overflow_assertions() {
  cout << "point2d: assertions skipped under NDEBUG\n";
}
#endif

} // namespace

int main() {
  basic_operations();
  debug_output();
  geometry_and_rotation();
  boundaries();
  hashing();
  random_identities();
  random_wide_reference();
  overflow_assertions();
  cout << "point2d: all checks passed\n";
}
