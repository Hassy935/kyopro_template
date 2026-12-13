#pragma once
#include <Library/core/common_setting.hpp>

class RandomGenerator {
  static_assert(std::numeric_limits<ull>::digits == 64,
                "RandomGenerator: ull must have 64 value bits");
  ull state;
  ull initial_seed;

  ull bounded(ull n) {
    // 最後の不完全な n 個組を棄却する．
    const ull last_full_start = max() - (n - 1);
    for (;;) {
      const ull x = (*this)();
      const ull r = x % n;
      if (x - r <= last_full_start) return r;
    }
  }

public:
  using result_type = ull;
  static constexpr ull min() { return 0; }
  static constexpr ull max() { return std::numeric_limits<ull>::max(); }

  explicit RandomGenerator(ull s = 0)
    : state(s), initial_seed(s) {}

  ull seed() const {
    return initial_seed;
  }

  void set_seed(ull s) {
    state = initial_seed = s;
  }

  ull operator()() {
    ull x = (state += 0x9e3779b97f4a7c15ULL);
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
  }

  ll randrange(ll n) {
    assert(n > 0 && "RandomGenerator::randrange: n must be positive");
    return ll(bounded(ull(n)));
  }

  ll randrange(ll l, ll r) {
    assert(l < r && "RandomGenerator::randrange: l must be less than r");
    return ll(ull(l) + bounded(ull(r) - ull(l)));
  }

  ll randint(ll l, ll r) {
    assert(l <= r && "RandomGenerator::randint: l must be at most r");
    const ull width = ull(r) - ull(l) + 1;
    // 幅が 2^64 の場合は生の64 bitを符号付き整数に変換する．
    if (width == 0) return ll((*this)());
    return ll(ull(l) + bounded(width));
  }

  double random() {
    return double((*this)() >> 11) * 0x1p-53;
  }

  double uniform(double a, double b) {
    assert(std::isfinite(a) && std::isfinite(b) && "RandomGenerator::uniform: endpoints must be finite");
    return std::lerp(a, b, random());
  }

  ull getrandbits(ll k) {
    assert(0 <= k && k <= 64 && "RandomGenerator::getrandbits: k must be in [0, 64]");
    if (k == 0) return 0;
    return (*this)() >> (64 - k);
  }

  template<class Container>
  typename Container::value_type choice(const Container& A) {
    const auto n = A.size();
    assert(n > 0 && "RandomGenerator::choice: container must not be empty");
    return A[bounded(ull(n))];
  }

  template<class Container>
  std::vector<typename Container::value_type> sample(const Container& A, ll k) {
    ull remaining = ull(A.size());
    assert(0 <= k && ull(k) <= remaining && "RandomGenerator::sample: k must be in [0, size]");
    std::vector<typename Container::value_type> result;
    if (k == 0) return result;
    result.reserve(k);

    // 1.5%以上では N <= (200/3) * k なので，密な配列も O(k) に収まる．
    if (i128(k) * 200 >= i128(remaining) * 3) {
      std::vector<ull> indices(remaining);
      std::iota(indices.begin(), indices.end(), 0ULL);
      for (ll i = 0; i < k; ++i, --remaining) {
        const ull j = bounded(remaining);
        result.push_back(A[indices[j]]);
        indices[j] = indices[remaining - 1];
      }
      return result;
    }

    std::unordered_map<ull, ull> moved;
    moved.reserve(k);
    auto original_index = [&](ull i) {
      const auto it = moved.find(i);
      return it == moved.end() ? i : it->second;
    };
    for (ll i = 0; i < k; ++i, --remaining) {
      const ull j = bounded(remaining);
      const ull last = remaining - 1;
      result.push_back(A[original_index(j)]);
      // 選んだ位置に末尾の要素を移し，末尾を抽出候補から外す．
      if (j != last) moved.insert_or_assign(j, original_index(last));
      moved.erase(last);
    }
    return result;
  }

  template<class Container>
  std::vector<typename Container::value_type> choices(const Container& A, ll k = 1) {
    assert(k >= 0 && "RandomGenerator::choices: k must be nonnegative");
    assert((k == 0 || A.size() > 0) && "RandomGenerator::choices: container must not be empty when k is positive");
    std::vector<typename Container::value_type> result;
    result.reserve(k);
    for (ll i = 0; i < k; ++i) result.push_back(choice(A));
    return result;
  }

  template<class Container>
  void shuffle(Container& A) {
    for (auto n = A.size(); n > 1; --n) {
      const auto j = bounded(ull(n));
      std::ranges::iter_swap(A.begin() + (n - 1), A.begin() + j);
    }
  }
};

using random_generator = RandomGenerator;
using rand_gen = RandomGenerator;
