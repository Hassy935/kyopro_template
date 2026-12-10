#include <Library/utility/random.hpp>

namespace {
using Clock = std::chrono::steady_clock;
using Values = std::vector<ll>;

constexpr ull SEED = 0x243f6a8885a308d3ULL;
constexpr ll SCALAR_CALLS = 5'000'000;
constexpr int REPEATS = 5;

struct Measurement {
  double ns;
  ull checksum;
  ull next;
};

void print_measurement(const char* api, const char* condition, ll n, ll k,
                       ll calls, int repeat, const Measurement& m) {
  const double per_call = m.ns / calls;
  std::cout << "measure,\"" << api << "\"," << condition << ',' << n << ',' << k
            << ',' << calls << ',' << repeat << ',' << per_call << ','
            << per_call / k << ',' << m.checksum << ',' << m.next << '\n';
}

template<class Operation>
Measurement measure_scalar(Operation operation) {
  RandomGenerator rng(SEED);
  ull checksum = 0;
  asm volatile("" : "+m"(rng) : : "memory");
  const auto start = Clock::now();
  for (ll i = 0; i < SCALAR_CALLS; ++i) checksum += operation(rng, i);
  asm volatile("" : "+r"(checksum), "+m"(rng) : : "memory");
  const auto stop = Clock::now();
  return {std::chrono::duration<double, std::nano>(stop - start).count(), checksum, rng()};
}

bool benchmark_scalar() {
  constexpr ll WIDTH = 1000;
  constexpr ll LOW = std::numeric_limits<ll>::min();
  constexpr ll HIGH = std::numeric_limits<ll>::max();
  Values bounds(SCALAR_CALLS), input(WIDTH);
  RandomGenerator setup(SEED + 1);
  for (ll& bound : bounds) bound = setup.randrange(1, 1'000'001);
  std::iota(input.begin(), input.end(), 0LL);
  ll runtime_width = std::ssize(input);
  asm volatile("" : "+r"(runtime_width));

  struct Case {
    const char* api;
    const char* condition;
    ll n;
    std::function<Measurement()> measure;
  };
  std::vector<Case> cases;
  auto add = [&](const char* api, const char* condition, ll n, auto op) {
    cases.push_back({api, condition, n, [op] { return measure_scalar(op); }});
    return cases.size() - 1;
  };
  add("operator()", "raw", 0, [](auto& rng, ll) { return rng(); });
  const auto fixed = add("randrange(n)", "constant_1000", WIDTH,
                         [](auto& rng, ll) { return rng.randrange(WIDTH); });
  const auto runtime_fixed = add("randrange(n)", "runtime_fixed_1000", WIDTH,
                                 [runtime_width](auto& rng, ll) { return rng.randrange(runtime_width); });
  add("randrange(n)", "variable", 0, [&bounds](auto& rng, ll i) { return rng.randrange(bounds[i]); });
  add("randrange(l,r)", "cross_zero", WIDTH, [](auto& rng, ll) { return rng.randrange(-500, 500); });
  add("randint(l,r)", "ordinary", WIDTH, [](auto& rng, ll) { return rng.randint(0, 999); });
  add("randint(l,r)", "cross_zero", WIDTH, [](auto& rng, ll) { return rng.randint(-500, 499); });
  add("randint(l,r)", "high_rejection", 0, [](auto& rng, ll) { return rng.randint(LOW, 0); });
  add("randint(l,r)", "full_width", 0, [](auto& rng, ll) { return rng.randint(LOW, HIGH); });
  add("random()", "unit_interval", 0, [](auto& rng, ll) { return std::bit_cast<ull>(rng.random()); });
  add("uniform(a,b)", "cross_zero", 0,
      [](auto& rng, ll) { return std::bit_cast<ull>(rng.uniform(-1000.0, 1000.0)); });
  add("getrandbits(k)", "bits_1", 0, [](auto& rng, ll) { return rng.getrandbits(1); });
  add("getrandbits(k)", "bits_32", 0, [](auto& rng, ll) { return rng.getrandbits(32); });
  add("getrandbits(k)", "bits_64", 0, [](auto& rng, ll) { return rng.getrandbits(64); });
  add("choice(A)", "vector", WIDTH, [&input](auto& rng, ll) { return rng.choice(input); });

  std::vector<Measurement> first(cases.size()), round(cases.size());
  for (int repeat = 0; repeat < REPEATS; ++repeat) {
    for (size_t i = 0; i < cases.size(); ++i) {
      const size_t pos = (i + repeat * 4) % cases.size();
      const auto& c = cases[pos];
      const auto m = round[pos] = c.measure();
      if (repeat == 0) first[pos] = m;
      if (m.checksum != first[pos].checksum || m.next != first[pos].next) {
        std::cerr << "Scalar replay mismatch: " << c.api << ' ' << c.condition << '\n';
        return false;
      }
      print_measurement(c.api, c.condition, c.n, 1, SCALAR_CALLS, repeat + 1, m);
    }
    if (round[fixed].checksum != round[runtime_fixed].checksum ||
        round[fixed].next != round[runtime_fixed].next) {
      std::cerr << "Constant and runtime fixed randrange disagree\n";
      return false;
    }
  }
  return true;
}

// 切り替えを導入する前の sample と同じ範囲変換・疎なインデックス管理．
Values sparse_sample(RandomGenerator& rng, const Values& input, ll k) {
  ull remaining = ull(input.size());
  Values result;
  if (k == 0) return result;
  result.reserve(k);

  std::unordered_map<ull, ull> moved;
  moved.reserve(k);
  auto original_index = [&](ull i) {
    const auto it = moved.find(i);
    return it == moved.end() ? i : it->second;
  };
  for (ll i = 0; i < k; ++i, --remaining) {
    const ull last_full_start = RandomGenerator::max() - (remaining - 1);
    ull x, j;
    do {
      x = rng();
      j = x % remaining;
    } while (x - j > last_full_start);
    const ull last = remaining - 1;
    result.push_back(input[original_index(j)]);
    if (j != last) moved.insert_or_assign(j, original_index(last));
    moved.erase(last);
  }
  return result;
}

Values dense_sample(RandomGenerator& rng, const Values& input, ll k) {
  std::vector<ull> indices(input.size());
  std::iota(indices.begin(), indices.end(), 0ULL);
  Values result;
  result.reserve(k);
  for (ll remaining = std::ssize(input); k > 0; --remaining, --k) {
    const ll last = remaining - 1;
    const ll selected = rng.randrange(remaining);
    std::swap(indices[selected], indices[last]);
    result.push_back(input[indices[last]]);
  }
  return result;
}

struct Batch {
  Measurement measure;
  std::vector<Values> outputs;
};

template<class Operation>
Batch measure_batch(std::vector<Values> outputs, Operation operation) {
  RandomGenerator rng(SEED);
  asm volatile("" : "+m"(rng), "+m"(outputs) : : "memory");
  const auto start = Clock::now();
  for (auto& output : outputs) operation(rng, output);
  asm volatile("" : "+m"(rng), "+m"(outputs) : : "memory");
  const auto stop = Clock::now();
  ull checksum = 0;
  for (const auto& output : outputs) {
    for (ll value : output) checksum = checksum * 0x9e3779b97f4a7c15ULL + ull(value);
  }
  return {{std::chrono::duration<double, std::nano>(stop - start).count(), checksum, rng()},
          std::move(outputs)};
}

bool benchmark_samples(const Values& input, ll k, int case_index) {
  const ll n = std::ssize(input);
  const ll calls = std::min(std::clamp(400'000'000 / n, 1LL, 2048LL),
                            std::max(1LL, 300'000 / k));
  auto hybrid_run = [&] {
    return measure_batch(std::vector<Values>(calls), [&](auto& rng, auto& output) {
      output = rng.sample(input, k);
    });
  };
  auto sparse_run = [&] {
    return measure_batch(std::vector<Values>(calls), [&](auto& rng, auto& output) {
      output = sparse_sample(rng, input, k);
    });
  };
  auto dense_run = [&] {
    return measure_batch(std::vector<Values>(calls), [&](auto& rng, auto& output) {
      output = dense_sample(rng, input, k);
    });
  };
  Measurement first{};
  for (int repeat = 0; repeat < REPEATS; ++repeat) {
    enum { HYBRID, SPARSE, DENSE };
    std::array<Batch, 3> batches{};
    for (size_t i = 0; i < batches.size(); ++i) {
      const size_t method = (i + repeat + case_index) % batches.size();
      switch (method) {
        case HYBRID: batches[method] = hybrid_run(); break;
        case SPARSE: batches[method] = sparse_run(); break;
        case DENSE: batches[method] = dense_run(); break;
      }
    }
    const auto& [hybrid, sparse, dense] = batches;
    if (repeat == 0) first = sparse.measure;
    if (hybrid.outputs != sparse.outputs || dense.outputs != sparse.outputs ||
        hybrid.measure.next != sparse.measure.next || dense.measure.next != sparse.measure.next ||
        sparse.measure.checksum != first.checksum || sparse.measure.next != first.next) {
      std::cerr << "Sample mismatch: N=" << n << " k=" << k << " repeat=" << repeat + 1 << '\n';
      return false;
    }
    print_measurement("sample", "hybrid", n, k, calls, repeat + 1, hybrid.measure);
    print_measurement("sample", "sparse", n, k, calls, repeat + 1, sparse.measure);
    print_measurement("sample", "dense", n, k, calls, repeat + 1, dense.measure);
  }
  return true;
}

template<class Run>
bool benchmark_container(const char* api, ll n, ll k, ll calls, Run run) {
  Measurement first{};
  for (int repeat = 0; repeat < REPEATS; ++repeat) {
    const auto batch = run();
    const auto m = batch.measure;
    if (repeat == 0) first = m;
    if (m.checksum != first.checksum || m.next != first.next) {
      std::cerr << "Container replay mismatch: " << api << " N=" << n << " k=" << k << '\n';
      return false;
    }
    print_measurement(api, "vector", n, k, calls, repeat + 1, m);
  }
  return true;
}

bool benchmark_containers() {
  int case_index = 0;
  for (const ll n : {1000LL, 100'000LL, 1'000'000LL}) {
    Values input(n);
    std::iota(input.begin(), input.end(), 0LL);
    const std::set<ll> counts{1, 10, 100, 1000, n / 2, n};
    for (const ll k : counts) {
      if (k > n) continue;
      if (!benchmark_samples(input, k, case_index++)) return false;
      const ll calls = std::clamp(300'000 / k, 1LL, 4096LL);
      if (!benchmark_container("choices", n, k, calls, [&] {
            return measure_batch(std::vector<Values>(calls), [&](auto& rng, auto& output) {
              output = rng.choices(input, k);
            });
          })) return false;
    }
    // この3種類の N では 1.5% に一致する整数 k がある．
    const ll boundary = n * 3 / 200;
    for (const ll k : {boundary - 1, boundary, boundary + 1}) {
      if (!benchmark_samples(input, k, case_index++)) return false;
    }
    const ll calls = std::max(1LL, 500'000 / n);
    if (!benchmark_container("shuffle", n, n, calls, [&] {
          return measure_batch(std::vector<Values>(calls, input), [](auto& rng, auto& output) {
            rng.shuffle(output);
          });
        })) return false;
  }
  return true;
}
}  // namespace

int main() {
  std::cout << std::fixed << std::setprecision(6)
            << "seed=" << SEED << " sizeof_ull=" << sizeof(ull) << '\n'
            << "record,api,condition,n,k,calls,repeat,ns_per_call,ns_per_element,checksum,next_word\n";
  if (!benchmark_scalar() || !benchmark_containers()) return 1;
  std::cout << "All replay and hybrid/sparse/dense output and final-state checks passed.\n";
}
