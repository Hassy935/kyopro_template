#include <Library/utility/random.hpp>

namespace random_test {

constexpr ll LO = std::numeric_limits<ll>::min();
constexpr ll HI = std::numeric_limits<ll>::max();
constexpr ull UMAX = std::numeric_limits<ull>::max();
constexpr i128 word_count = i128(1) << 64;
constexpr ull SEED = 0x714A9326ULL;
constexpr ull ZERO_WORD_SEED = 0x61c8864680b583ebULL;
constexpr ull MAX_WORD_SEED = 0x31628af67b2131abULL;

void check(bool ok, const char* label, ull initial = SEED, ll step = 0) {
  if (ok) return;
  std::cerr << "[FAIL] " << label << " seed=" << initial << " step=" << step << '\n';
  std::exit(1);
}

ll signed_word(ull x) {
  const i128 wide = x;
  return ll(wide <= HI ? wide : wide - word_count);
}

// 2^64 を広い整数に保持し，完全なブロックの終端で受理を判定する．
ull reference_index(RandomGenerator& raw, i128 width) {
  const i128 limit = word_count / width * width;
  ull x;
  do {
    x = raw();
  } while (i128(x) >= limit);
  return ull(i128(x) % width);
}

ll reference_int(RandomGenerator& raw, ll l, ll r, bool inclusive) {
  const i128 width = i128(r) - l + inclusive;
  if (width == word_count) return signed_word(raw());
  return ll(i128(l) + reference_index(raw, width));
}

void raw_and_seed() {
  constexpr std::array<ull, 4> zero_words{
    0xe220a8397b1dcdafULL, 0x6e789e6aa1b965f4ULL, 0x06c45d188009454fULL, 0xf88bb8a8724c81ecULL,
  };
  constexpr std::array<ull, 4> max_words{
    0xe4d971771b652c20ULL, 0xe99ff867dbf682c9ULL, 0x382ff84cb27281e9ULL, 0x6d1db36ccba982d2ULL,
  };
  RandomGenerator default_rng, zero(0), full(UMAX);
  const RandomGenerator fixed(SEED);
  check(default_rng.seed() == 0, "default seed getter", 0);
  check(zero.seed() == 0, "explicit zero seed getter", 0);
  check(fixed.seed() == SEED, "const explicit seed getter");
  for (std::size_t i = 0; i < zero_words.size(); ++i) {
    check(default_rng() == zero_words[i], "default seed reference word", 0, i);
    check(zero() == zero_words[i], "explicit zero seed reference word", 0, i);
    check(full.seed() == UMAX, "maximum seed stays fixed across draws", UMAX, i);
    check(full() == max_words[i], "maximum seed reference word", UMAX, i);
  }
  check(default_rng.seed() == 0, "default seed stays fixed after draws", 0);
  RandomGenerator a(0), b(UMAX);
  for (std::size_t i = 0; i < zero_words.size(); ++i) {
    check(b() == max_words[i] && a() == zero_words[i], "independent interleaved instances", 0, i);
  }
  auto copy = b;
  RandomGenerator assigned(SEED);
  assigned = b;
  check(copy.seed() == UMAX, "copied seed", UMAX);
  check(assigned.seed() == UMAX, "assigned seed", UMAX);
  for (ll i = 0; i < 64; ++i) {
    const ull expected = b();
    check(copy() == expected, "copied state", UMAX, i);
    check(assigned() == expected, "assigned state", UMAX, i);
  }
  a.set_seed(UMAX);
  check(a.seed() == UMAX, "updated maximum seed", UMAX);
  for (ull word : max_words) check(a() == word, "reseeding to maximum", UMAX);
  a.set_seed(a.seed());
  for (ull word : max_words) check(a() == word, "restart from stored seed", UMAX);
  a.set_seed(0);
  check(a.seed() == 0, "updated zero seed", 0);
  for (ull word : zero_words) check(a() == word, "reseeding to zero", 0);
}

void integer_ranges() {
  RandomGenerator rng(SEED), raw(SEED);
  constexpr std::pair<ll, ll> edges[] = {
    {-25, -10}, {-10, 10}, {10, 25}, {LO, LO}, {HI, HI}, {LO, LO + 1},
    {HI - 1, HI}, {LO, 0}, {-1, HI}, {LO, HI - 1}, {LO, HI},
  };
  for (auto [l, r] : edges) {
    if (l < r) {
      const ll value = rng.randrange(l, r);
      check(l <= value && value < r && value == reference_int(raw, l, r, false), "half-open edge");
    }
    const ll value = rng.randint(l, r);
    check(l <= value && value <= r && value == reference_int(raw, l, r, true), "closed edge");
  }

  for (ll n : {1LL, 10LL, 1024LL, HI}) {
    const ll value = rng.randrange(n);
    check(0 <= value && value < n && value == reference_int(raw, 0, n, false), "one-argument edge");
  }
  check(rng() == raw(), "edge integer draw counts");

  for (ll single : {LO, 0LL, HI}) {
    RandomGenerator one(SEED), one_raw(SEED);
    check(one.randrange(1) == 0 && one.randint(single, single) == single, "singleton values");
    one_raw();
    one_raw();
    check(one() == one_raw(), "each singleton consumes one word");
  }

  for (ull initial : {0ULL, MAX_WORD_SEED}) {
    RandomGenerator reject(initial), reject_raw(initial);
    const ll right = initial == 0 ? 1 : HI;
    const auto first = reject_raw();
    const auto accepted = reject_raw();
    const i128 width = i128(right) - LO;
    const i128 limit = word_count / width * width;
    check(i128(first) >= limit && i128(accepted) < limit, "forced one rejection fixture", initial);
    check(reject.randrange(LO, right) == ll(i128(LO) + i128(accepted) % width),
          "rejection on a wide interval", initial);
    check(reject() == reject_raw(), "rejection consumed two words", initial);
  }

  // 全幅の閉区間で，符号付き表現の両端を実際に生成する．
  for (auto [initial, value] : std::array<std::pair<ull, ll>, 2>{
         {{0x2fedf1efce1d5545ULL, LO}, {0x0d4f88b4067761bdULL, HI}}}) {
    RandomGenerator all(initial), all_raw(initial);
    check(signed_word(all_raw()) == value && all.randint(LO, HI) == value, "full-width endpoints", initial);
    check(all() == all_raw(), "full width consumes one word", initial);
  }

  std::mt19937_64 data(SEED);
  for (ll i = 0; i < 10000; ++i) {
    ll l = signed_word(data()), r = signed_word(data());
    if (r < l) std::swap(l, r);
    const ll closed = rng.randint(l, r);
    check(l <= closed && closed <= r && closed == reference_int(raw, l, r, true),
          "randomized closed interval", SEED, i);
    if (l < r) {
      const ll half_open = rng.randrange(l, r);
      check(l <= half_open && half_open < r && half_open == reference_int(raw, l, r, false),
            "randomized half-open interval", SEED, i);
    }
  }
  check(rng() == raw(), "randomized integer draw counts");
}

double reference_real(RandomGenerator& raw) {
  return std::ldexp(double(raw() / 2048), -53);
}

void reals_and_bits() {
  for (ull initial : {ZERO_WORD_SEED, MAX_WORD_SEED, SEED}) {
    RandomGenerator rng(initial), raw(initial);
    for (ll i = 0; i < 1024; ++i) {
      const double value = rng.random();
      check(0.0 <= value && value < 1.0 && value == reference_real(raw), "upper 53 bits", initial, i);
    }
    check(rng() == raw(), "random consumes one word", initial);
  }

  constexpr double big = std::numeric_limits<double>::max();
  constexpr std::pair<double, double> ranges[] = {
    {-2.5, 6.0}, {6.0, -2.5}, {3.0, 3.0}, {-big, big}, {big, -big}, {big, big},
  };
  for (auto [a, b] : ranges) {
    RandomGenerator rng(SEED), raw(SEED);
    for (ll i = 0; i < 128; ++i) {
      const double value = rng.uniform(a, b);
      check(std::isfinite(value) && std::min(a, b) <= value && value <= std::max(a, b)
            && value == std::lerp(a, b, reference_real(raw)), "uniform real interval", SEED, i);
    }
    check(rng() == raw(), "uniform consumes one word including equal bounds");
  }

  for (ll k = 0; k <= 64; ++k) {
    for (ull initial : {0ULL, UMAX, MAX_WORD_SEED}) {
      RandomGenerator bits(initial), raw(initial);
      const ull expected = k == 0 ? 0 : ull(i128(raw()) / (i128(1) << (64 - k)));
      check(bits.getrandbits(k) == expected, "getrandbits value", initial, k);
      check(bits() == raw(), "getrandbits word consumption", initial, k);
    }
  }
}

template<class Container>
auto dense_sample(const Container& A, ll k, RandomGenerator& raw) {
  std::vector<ull> indices(A.size());
  std::iota(indices.begin(), indices.end(), 0ULL);
  std::vector<typename Container::value_type> result;
  for (ull remaining = A.size(); k > 0; --remaining, --k) {
    const ull j = reference_index(raw, remaining);
    std::swap(indices[j], indices[remaining - 1]);
    result.push_back(A[indices[remaining - 1]]);
  }
  return result;
}

struct LargeIndexSequence {
  using value_type = ull;
  // 3 * size() は 64 bit の符号なし整数でも表現できない．
  ull size() const { return UMAX / 3 + 1; }
  ull operator[](ull index) const { return index; }
};

void sample_hybrid_paths() {
  struct BoundaryCase {
    ll n;
    std::vector<ll> expected;
    ull next_word;
  };
  // 疎な方式のみの旧版で得た抽出順と，抽出直後の生の乱数．
  const std::array<BoundaryCase, 5> cases{{
      {200, {113, 126}, 17668339341392147745ULL},
      {200, {113, 126, 183}, 2125307699776046181ULL},
      {200, {113, 126, 183, 104}, 4672383140878763777ULL},
      {201, {156, 151, 65}, 2125307699776046181ULL},
      {201, {156, 151, 65, 165}, 4672383140878763777ULL},
  }};
  for (const auto& [n, expected, next_word] : cases) {
    std::vector<ll> input(n);
    std::iota(input.begin(), input.end(), 0LL);
    const ll k = std::ssize(expected);
    RandomGenerator rng(SEED), raw(SEED);
    const auto selected = rng.sample(input, k);
    const ull next = rng();
    const std::string context = " (N=" + std::to_string(n) + ")";
    check(selected == expected && next == next_word,
          ("sample boundary vs previous sample" + context).c_str(), SEED, k);
    check(selected == dense_sample(input, k, raw) && next == raw(),
          ("sample boundary vs dense indices" + context).c_str(), SEED, k);
  }

  std::vector<ll> input(1'000'000);
  std::iota(input.begin(), input.end(), 0LL);
  for (const ull initial : {0ULL, SEED, UMAX}) {
    for (const ll k : {1LL, 14'999LL, 15'000LL, 500'000LL}) {
      RandomGenerator rng(initial), raw(initial);
      check(rng.sample(input, k) == dense_sample(input, k, raw),
            "sample N=1000000 vs dense indices", initial, k);
      check(rng() == raw(), "sample N=1000000 word consumption", initial, k);
    }
  }

  const LargeIndexSequence large_input;
  RandomGenerator rng(SEED), raw(SEED);
  check(rng.sample(large_input, 1) == std::vector<ull>{reference_index(raw, large_input.size())},
        "sample threshold with a size exceeding the 64-bit product", SEED, 1);
  check(rng() == raw(), "sample large virtual input word consumption", SEED, 1);
}

template<class Container>
void container_operations(const Container& input, ull initial = SEED) {
  using Value = typename Container::value_type;
  using Result = std::vector<Value>;
  RandomGenerator rng(initial), raw(initial);
  static_assert(std::same_as<decltype(rng.choice(input)), Value>);
  static_assert(std::same_as<decltype(rng.sample(input, 1)), Result>);
  static_assert(std::same_as<decltype(rng.choices(input)), Result>);

  const auto original = input;
  const ll n = ll(input.size());
  if (n > 0) {
    for (ll i = 0; i < 64; ++i) {
      check(rng.choice(input) == input[reference_index(raw, n)], "choice value", initial, i);
    }
  }
  auto shuffled = input;
  rng.shuffle(shuffled);
  auto expected_shuffle = input;
  for (ll remaining = n; remaining > 1; --remaining) {
    const ull j = reference_index(raw, remaining);
    const Value last = expected_shuffle[remaining - 1];
    expected_shuffle[remaining - 1] = expected_shuffle[j];
    expected_shuffle[j] = last;
  }
  check(shuffled == expected_shuffle, "Fisher-Yates output", initial);
  std::sort(shuffled.begin(), shuffled.end());
  std::vector<Value> sorted(input.begin(), input.end());
  std::sort(sorted.begin(), sorted.end());
  check(std::equal(shuffled.begin(), shuffled.end(), sorted.begin(), sorted.end()), "shuffle permutation", initial);
  check(rng() == raw(), "choice and shuffle word consumption", initial);

  for (ll k : {0LL, 1LL, n / 2, n}) {
    if (k > n) continue;
    const auto selected = rng.sample(input, k);
    check(ll(selected.size()) == k && selected == dense_sample(input, k, raw), "sample vs dense indices", initial, k);
    check(rng() == raw(), "sample word consumption", initial, k);
  }

  const ll with_replacement = n > 0 ? n + 5 : 0;
  for (ll k : {0LL, 1LL, n, with_replacement}) {
    if (n == 0 && k != 0) continue;
    Result expected;
    for (ll i = 0; i < k; ++i) expected.push_back(raw.choice(input));
    check(rng.choices(input, k) == expected, "choices vs repeated choice", initial, k);
    check(rng() == raw(), "choices word consumption", initial, k);
  }
  if (n > 0) {
    check(rng.choices(input) == Result{raw.choice(input)}, "choices default is one", initial);
    check(rng() == raw(), "default choices word consumption", initial);
  }
  check(input == original, "input container preserved", initial);
}

void containers_and_mixed_replay() {
  container_operations(std::vector<int>{0, 1, 1, 3, 5, 5});
  container_operations(std::array{1, 2, 3, 4, 5});
  container_operations(std::string("splitmix"));
  container_operations(std::vector<bool>{true, false, true, false, true});
  container_operations(std::vector<bool>{true});
  container_operations(std::vector<int>{});
  container_operations(std::array<int, 0>{});
  container_operations(std::string{});
  container_operations(std::vector<bool>{});

  std::vector<ll> positions(128);
  std::iota(positions.begin(), positions.end(), 0LL);
  RandomGenerator rng(SEED);
  for (ll i = 0; i < 128; ++i) {
    auto selected = rng.sample(positions, i + 1);
    std::sort(selected.begin(), selected.end());
    check(ll(selected.size()) == i + 1 && selected.front() >= 0 && selected.back() < 128
          && std::adjacent_find(selected.begin(), selected.end()) == selected.end(),
          "sample size, range, and distinct indices", SEED, i);
  }

  auto mixed = [](RandomGenerator& engine) {
    const std::array values{2, 1, 1, 7, 9};
    auto shuffled = values;
    engine.shuffle(shuffled);
    return std::tuple{engine(), engine.randrange(5), engine.randrange(-8, 6), engine.randint(LO, HI),
                      engine.random(), engine.uniform(10, -3), engine.getrandbits(0), engine.getrandbits(64),
                      engine.choice(values), engine.sample(values, 3), engine.choices(values, 8), shuffled};
  };
  RandomGenerator first(SEED), second(SEED);
  for (ll i = 0; i < 1000; ++i) check(mixed(first) == mixed(second), "mixed replay", SEED, i);
  check(first() == second(), "state after mixed replay");
}

void standard_interoperation() {
  static_assert(std::same_as<random_generator, RandomGenerator>);
  static_assert(std::same_as<rand_gen, RandomGenerator>);
  static_assert(std::same_as<RandomGenerator::result_type, ull>);
  static_assert(std::uniform_random_bit_generator<RandomGenerator>);
  static_assert(RandomGenerator::min() == 0 && RandomGenerator::max() == UMAX);
  static_assert(std::same_as<decltype(&RandomGenerator::seed), ull (RandomGenerator::*)() const>);
  static_assert(std::same_as<decltype(&RandomGenerator::set_seed), void (RandomGenerator::*)(ull)>);
  static_assert(sizeof(RandomGenerator) == 2 * sizeof(ull));

  random_generator rng(SEED);
  rand_gen replay(SEED);
  const std::array original{1, 3, 5, 7, 9};
  auto a = original, b = original;
  std::shuffle(a.begin(), a.end(), rng);
  std::shuffle(b.begin(), b.end(), replay);
  check(a == b && std::is_permutation(a.begin(), a.end(), original.begin(), original.end()),
        "std::shuffle interoperability");
  std::uniform_int_distribution<ll> integers(-100, 100), wide(LO, HI);
  std::uniform_real_distribution<double> reals(0.0, 1.0);
  for (ll i = 0; i < 500; ++i) {
    const ll value = integers(rng);
    check(-100 <= value && value <= 100 && value == integers(replay), "standard integer distribution", SEED, i);
    check(wide(rng) == wide(replay), "standard full-width integer distribution", SEED, i);
    const double real = reals(rng);
    check(0 <= real && real < 1 && real == reals(replay), "standard real distribution", SEED, i);
  }
}

} // namespace random_test

int main() {
  random_test::raw_and_seed();
  random_test::integer_ranges();
  random_test::reals_and_bits();
  random_test::containers_and_mixed_replay();
  random_test::sample_hybrid_paths();
  random_test::standard_interoperation();
  std::cout << "random: all tests passed (seed=" << random_test::SEED << ")\n";
}
