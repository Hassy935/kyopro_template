#include <Library/utility/compress.hpp>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include <iostream>
#include <limits>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace compress_test {
constexpr unsigned long long SEED = 0xC09E5526ULL;
constexpr ll RANDOM_CASES = 2000;
constexpr ll LO = std::numeric_limits<ll>::min();
constexpr ll HI = std::numeric_limits<ll>::max();
ll case_id = 0;
const char* phase = "initial";

// NDEBUG に依存しないチェック．
void check(bool ok, const char* label) {
  if (ok) return;
  std::cerr << "[FAIL] " << label << " phase=" << phase
            << " case=" << case_id << " seed=" << SEED << '\n';
  std::exit(1);
}

// std::set によりソート済みの異なる値を独立に構築する．
// 検索の参照値は二分探索を使わず，線形走査で求める．
template<class T, bool AutoBuild>
void verify(const compress<T,AutoBuild>& cp, const std::vector<T>& input,
            const std::vector<T>& queries) {
  const std::set<T> ref(input.begin(), input.end());
  const std::vector<T> expected(ref.begin(), ref.end());
  check(cp.values() == expected, "values");
  check(std::vector<T>(cp.begin(),cp.end()) == expected, "iteration");
  if (!expected.empty()) {
    check(cp.front() == expected.front(), "front");
    check(cp.back() == expected.back(), "back");
  }
  check(cp.size() == std::ssize(expected), "size");
  check(cp.empty() == expected.empty(), "empty");

  for (ll j = 0; j < std::ssize(expected); ++j) {
    const T value = expected[j];
    check(cp[j] == value, "operator[]");
    check(cp.get(value) == j, "get");
    check(cp(value) == j, "operator()");
    check(cp[cp(value)] == value, "round trip");
    check(cp.contains(value), "contains registered");
    check(cp.lower_bound_index(value) == j, "lower registered");
    check(cp.upper_bound_index(value) == j+1, "upper registered");
  }

  for (const T& value : queries) {
    ll low = 0, high = 0;
    bool found = false;
    for (const T& elem : ref) {
      low += elem < value;
      high += !(value < elem);
      found = found || elem == value;
    }
    check(cp.contains(value) == found, "contains query");
    check(cp.lower_bound_index(value) == low, "lower query");
    check(cp.upper_bound_index(value) == high, "upper query");
    if (found) {
      check(cp.get(value) == low, "get query");
      check(cp(value) == low, "operator() query");
    }
  }
}

template<class T>
void construction(const std::vector<T>& input, const std::vector<T>& queries) {
  compress<T> cp(input);
  verify(cp, input, queries);
  cp.build(); // 再構築は冪等．
  verify(cp, input, queries);
  compress<T> incremental;
  for (const T& value : input) incremental.add(value);
  incremental.build();
  verify(incremental, input, queries);
}

void boundaries() {
  phase = "boundaries";
  const std::vector<ll> queries = {LO, LO+1, -100, -2, -1, 0, 1, 2,
                                   5, 10, 20, 30, 40, HI-1, HI};
  construction<ll>({}, queries);
  construction<ll>({0}, queries);
  construction<ll>({HI}, queries);
  construction<ll>({LO}, queries);
  construction<ll>(std::vector<ll>(1000, -2), queries);
  construction<ll>({LO, HI, LO, 0, -1, 1, HI, HI-1, LO+1}, queries);
  construction<ll>({-2,-1,0,1,2}, queries);
  construction<ll>({2,1,0,-1,-2}, queries);

  compress<ll> cp;
  verify(cp, {}, queries);
  cp.add(10, 30, 20, 10);
  cp.build();
  verify(cp, {10,30,20,10}, queries);
  cp.add(5, 40, 20);
  cp.build();
  verify(cp, {10,30,20,10,5,40,20}, queries);
  cp.add(LO);
  cp.add(HI);
  cp.build();
  verify(cp, {10,30,20,5,40,LO,HI}, queries);
  cp.clear();
  cp.build();
  verify(cp, {}, queries);
  cp.add(0);
  cp.build();
  verify(cp, {0}, queries);
}

void types() {
  phase = "types";
  construction<std::string>({"abc", "", "a", "aa", "abc", "z"},
                            {"", "a", "ab", "abc", "b", "zz"});
  using P = std::pair<ll,ll>;
  construction<P>({{1,2},{0,3},{1,1},{1,2},{LO,HI}},
                  {{0,0},{1,1},{1,3},{HI,HI},{LO,HI}});
  using U = std::tuple<ll,ll,ll>;
  construction<U>({{1,2,3},{1,2,2},{0,5,3},{1,2,3}},
                  {{0,0,0},{1,2,2},{1,2,4},{2,0,0}});
  construction<double>({-1.5,0.0,1.25,-1.5,3.75}, {-2.,0.,.5,1.25,4.});

  // vector<bool> の要素参照に対応していることを確認する．
  static_assert(std::is_same_v<decltype(std::declval<const compress<ll>&>()[0]), const ll&>);
  static_assert(std::is_same_v<decltype(std::declval<const compress<bool>&>()[0]), bool>,
                "compress<bool>::operator[] must return bool by value");
  construction<bool>({}, {false,true});
  construction<bool>({true,true}, {false,true});
  construction<bool>({false,false}, {false,true});
  construction<bool>({true,false,true,false}, {false,true});
  compress<bool> flags;
  flags.add(true, false, true);
  flags.build();
  verify(flags, {true,false,true}, {false,true});
}

void randomized() {
  phase = "randomized";
  std::mt19937_64 rng(SEED);
  std::uniform_int_distribution<ll> small(-30,30), wide(LO,HI), len(0,200);
  for (case_id = 0; case_id < RANDOM_CASES; ++case_id) {
    std::vector<ll> input, queries = {LO,HI,-1,0,1};
    const ll length = len(rng);
    for (ll j = 0; j < length; ++j)
      input.push_back(case_id%2 ? small(rng) : wide(rng));
    for (ll j = 0; j < 20; ++j) {
      queries.push_back(small(rng));
      queries.push_back(wide(rng));
    }
    compress<ll> cp(input);
    verify(cp, input, queries);
    for (ll j = 0; j < 3; ++j) {
      const ll x = small(rng), y = wide(rng), z = small(rng);
      cp.add(x,y,z);
      input.insert(input.end(), {x,y,z});
      cp.build();
      verify(cp, input, queries);
    }
  }
}
template<bool AutoBuild>
void modes() {
  phase = "modes";
  using C = compress<ll,AutoBuild>;
  C cp;
  const C empty_input(std::vector<ll>{});
  check(cp.is_built() && empty_input.is_built(), "empty constructors");
  const C from_array({2,1,2});
  check(from_array.is_built() == !AutoBuild, "array constructor mode");
  check(from_array.size() == 2 && from_array.is_built(), "const construction");
  from_array.build();

  cp.push_back(4);
  cp.add(4,7,7);
  cp.push_back(cp.back());
  const auto old_index = cp(7);
  cp.push_back(10);
  check(cp.is_built() && cp(7) == old_index && cp.size() == 3, "ordered append");
  cp.add(std::vector<ll>{});
  check(cp.is_built(), "empty addition");
  cp.add(3);
  cp.reserve(100);
  check(!cp.empty() && !cp.is_built(), "reserve and empty on pending input");
  cp.add(std::vector<ll>{10,15},std::vector<ll>{2,2},std::vector<ll>{0});
  check(!cp.is_built(), "bulk add does not build");
  if constexpr (!AutoBuild) cp.build();
  check(cp(7) == old_index+3, "index after rebuild");
  verify(cp, {4,7,10,3,10,15,2,0}, {1,9,12});
  cp.add(-1);
  cp.clear();
  check(cp.empty() && cp.is_built(), "clear pending input");
  cp.add(1,std::vector<ll>{2},3,std::vector<ll>{4,5},6);
  check(cp.is_built(), "mixed ordered addition");
  verify(cp, {1,2,3,4,5,6}, {0,7});
}

void aliases() {
  phase = "aliases";
  using S = std::string;
  using V = std::vector<S>;
  const S a(80,'a'), b(80,'b'), c(80,'c');
  // 次の挿入で必ず再確保されるよう，実際の容量まで昇順に埋める．
  auto make_full = [&] {
    compress<S> cp;
    cp.add(a,b);
    while (cp.size() < static_cast<ll>(cp.values().capacity()))
      cp.push_back(cp.back()+"z");
    return cp;
  };
  for (int operation=0; operation<6; ++operation) {
    auto cp = make_full();
    const auto capacity = cp.values().capacity();
    V expected = cp.values();
    const V extra = {c};
    switch (operation) {
      case 0: cp.add(cp[0]); break;
      case 1: cp.add(cp[0],cp[1]); break;
      case 2: cp.add(cp.values()); break;
      case 3: cp.add(cp.values(),extra,cp[0]); expected.push_back(c); break;
      case 4: cp.add(cp[0],cp.values(),cp.values(),cp.back()); break;
      case 5: cp.add("0",cp[1].c_str(),extra,cp[0].c_str());
              expected.insert(expected.end(), {"0",c}); break;
    }
    check(!cp.is_built(), "self add state");
    verify(cp, expected, {});
    check(cp.values().capacity() > capacity, "self add reallocation");
  }

  compress<bool,false> flags({true,false});
  flags.add(flags.values(),flags.front(),flags.values(),flags.back());
  flags.build();
  verify(flags, {true,false}, {false,true});

  compress<ll> numbers;
  numbers.add(1,2);
  const auto& storage = numbers.values();
  numbers.add(numbers[0],storage,storage);
  check(storage == std::vector<ll>{1,2,1,1,2,1,2}, "original length for each self argument");
  // vector<T> そのものだけが配列引数．他の型の暗黙変換は従来どおり T を使う．
  struct Convertible {
    operator ll() const { return 3; }
    operator std::vector<ll>() const { return {9}; }
  };
  numbers.add(Convertible{},Convertible{});
  verify(numbers, {1,2,3}, {9});

  compress<std::pair<int,int>> pairs;
  pairs.add({1,2},std::pair<short,short>{2,3});
  pairs.add({});
  pairs.build();
  verify(pairs, {{0,0},{1,2},{2,3}}, {});
  using C = compress<ll>;
  static_assert(std::is_same_v<decltype(std::declval<C&>().values()), const std::vector<ll>&>);
  static_assert(std::is_same_v<decltype(std::declval<C&>().begin()), std::vector<ll>::const_iterator>);
  static_assert(std::is_same_v<decltype(std::declval<C&>().end()), std::vector<ll>::const_iterator>);
  static_assert(std::is_same_v<decltype(std::declval<C&>().front()), const ll&>);
  static_assert(std::is_same_v<decltype(std::declval<C&>().back()), const ll&>);
  static_assert(std::is_same_v<decltype(flags.front()), bool>);
  static_assert(std::is_same_v<decltype(flags.back()), bool>);
}

template<bool AutoBuild>
void operation_sequences() {
  phase = AutoBuild ? "automatic operations" : "manual operations";
  std::mt19937_64 rng(SEED);
  compress<ll,AutoBuild> cp;
  std::set<ll> ref;
  bool built = true;
  auto record = [&](ll x) {
    if (!ref.empty() && x < *ref.rbegin()) built = false;
    ref.insert(x);
  };
  for (case_id=0; case_id<4000; ++case_id) {
    const ll x = static_cast<ll>(rng()%61)-30;
    const std::vector<ll> batch = {x+1,x,x+3};
    switch (rng()%9) {
      case 0: cp.add(x); record(x); break;
      case 1: cp.add(batch); for (ll v : batch) record(v); break;
      case 2:
        cp.add(x,batch,x-1);
        record(x);
        for (ll v : batch) record(v);
        record(x-1);
        break;
      case 3: cp.clear(); ref.clear(); built=true; break;
      case 4: cp.reserve(rng()%100); break;
      case 5: cp.build(); built=true; break;
      case 6:
        if (built) {
          const ll next = ref.empty() ? x : *ref.rbegin()+static_cast<ll>(rng()%2);
          cp.push_back(next);
          record(next);
        }
        break;
      default:
        if (!AutoBuild && !built) cp.build();
        check(cp.size() == std::ssize(ref), "operation size");
        built=true;
        break;
    }
    check(cp.is_built() == built && cp.empty() == ref.empty(), "operation state");
    if (built) verify(cp,std::vector<ll>(ref.begin(),ref.end()),{x});
  }
}

template<class F>
void expect_assert(const char* message, F run) {
  int fds[2];
  check(pipe(fds) == 0, "diagnostic pipe");
  const pid_t child = fork();
  check(child >= 0, "fork");
  if (child == 0) {
    const rlimit no_core{0,0};
    if (setrlimit(RLIMIT_CORE,&no_core) != 0 || dup2(fds[1],STDERR_FILENO) < 0) _exit(2);
    close(fds[0]);
    close(fds[1]);
    run();
    _exit(0);
  }
  close(fds[1]);
  std::string diagnostic;
  char buffer[512];
  for (;;) {
    const ssize_t n = read(fds[0],buffer,sizeof(buffer));
    if (n == 0) break;
    if (n < 0 && errno == EINTR) continue;
    check(n > 0, "read diagnostic");
    diagnostic.append(buffer,n);
  }
  close(fds[0]);
  int status;
  pid_t waited;
  do { waited = waitpid(child,&status,0); } while (waited < 0 && errno == EINTR);
  check(waited == child && WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT &&
        diagnostic.contains(message),message);
}

void query_modes() {
  phase = "query modes";
  auto query = [](const auto& cp, int op) {
    switch (op) {
      case 0: return cp.size() == 2;
      case 1: return cp.get(3) == 1;
      case 2: return cp(1) == 0;
      case 3: return cp[0] == 1;
      case 4: return cp.contains(3);
      case 5: return cp.lower_bound_index(2) == 1;
      case 6: return cp.upper_bound_index(3) == 2;
      case 7: return cp.front() == 1;
      case 8: return cp.back() == 3;
      case 9: return *cp.begin() == 1;
      case 10: return *std::prev(cp.end()) == 3;
      default: return cp.values() == std::vector<ll>{1,3};
    }
  };
  for (int op=0; op<12; ++op) {
    const compress<ll> cp({3,1,3});
    check(query(cp,op) && cp.is_built(), "const query builds");
#ifndef NDEBUG
    compress<ll,false> manual;
    manual.add(3,1,3);
    expect_assert("compress::ensure_built: call build() before querying",
                  [&]{ query(manual,op); });
#endif
  }
#ifndef NDEBUG
  compress<ll> cp;
  expect_assert("compress::front: empty set",[&]{ cp.front(); });
  expect_assert("compress::back: empty set",[&]{ cp.back(); });
  expect_assert("compress::reserve: negative capacity",[&]{ cp.reserve(-1); });
  cp.add(2,4);
  expect_assert("compress::operator[]: index out of range",[&]{ cp[-1]; });
  expect_assert("compress::operator[]: index out of range",[&]{ cp[cp.size()]; });
  expect_assert("compress::get: value is not registered",[&]{ cp.get(3); });
  expect_assert("compress::get: value is not registered",[&]{ cp(5); });
  expect_assert("compress::push_back: value is below the maximum",[&]{ cp.push_back(2); });
  cp.add(1);
  expect_assert("compress::push_back: call build() before appending",[&]{ cp.push_back(5); });
#endif
}
} // namespace compress_test

int main() {
  compress_test::boundaries();
  compress_test::types();
  compress_test::modes<true>();
  compress_test::modes<false>();
  compress_test::aliases();
  compress_test::query_modes();
  compress_test::operation_sequences<true>();
  compress_test::operation_sequences<false>();
  compress_test::randomized();
  std::cout << "compress: all tests passed (seed=" << compress_test::SEED
            << ", random iterations=" << compress_test::RANDOM_CASES << ")\n";
}
