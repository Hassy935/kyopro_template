#include <Library/utility/timer.hpp>

namespace {
using Clock = std::chrono::steady_clock;
constexpr size_t API_CALLS = 2'000'000;
constexpr size_t ITERATIONS = 4'194'304;
constexpr int REPEATS = 5;
constexpr double LIMIT = 3'600.0;

struct Measurement {
  double ns;
  ull search_checksum;
  double time_checksum;
};

template<class Operation>
Measurement measure_api(Operation operation) {
  Timer tm;
  double sum = 0.0;
  asm volatile("" : "+m"(tm) : : "memory");
  const auto start = Clock::now();
  for (size_t i = 0; i < API_CALLS; ++i) operation(tm, sum);
  asm volatile("" : : "m"(tm), "m"(sum) : "memory");
  const auto stop = Clock::now();
  if (tm.expired(LIMIT)) {
    std::cerr << "Benchmark exceeded the non-expired test limit\n";
    std::exit(1);
  }
  return {std::chrono::duration<double, std::nano>(stop - start).count(), 0, sum};
}

template<size_t Interval>
Measurement measure_search() {
  const Timer tm;
  ull candidate = 0x243f6a8885a308d3ULL;
  ull best = 0;
  double sum = 0.0;
  asm volatile("" : "+r"(candidate) : "m"(tm) : "memory");
  const auto start = Clock::now();
  for (size_t i = 1; i <= ITERATIONS; ++i) {
    candidate = (candidate ^ (candidate >> 17)) * 0x9e3779b97f4a7c15ULL;
    best = std::max(best, candidate >> 32);
    if constexpr (Interval != 0) {
      if (i % Interval == 0) sum += tm.elapsed();
    }
  }
  asm volatile("" : : "r"(candidate), "r"(best), "m"(sum) : "memory");
  const auto stop = Clock::now();
  return {std::chrono::duration<double, std::nano>(stop - start).count(), candidate ^ best, sum};
}

struct BenchmarkCase {
  const char* name;
  Measurement (*run)();
};

void run_suite(std::string_view suite, size_t calls, std::span<const BenchmarkCase> cases) {
  std::optional<ull> expected;
  for (int repeat = 0; repeat < REPEATS; ++repeat) {
    for (size_t i = 0; i < cases.size(); ++i) {
      const auto& test = cases[(i + 2 * repeat) % cases.size()];
      const auto m = test.run();
      if (!expected) expected = m.search_checksum;
      if (m.search_checksum != *expected || !std::isfinite(m.time_checksum)) {
        std::cerr << "Checksum mismatch: " << test.name << '\n';
        std::exit(1);
      }
      std::cout << "measure," << suite << ',' << test.name << ',' << calls << ','
                << repeat + 1 << ',' << m.ns << ',' << m.ns / calls << ','
                << m.search_checksum << ',' << m.time_checksum << '\n';
    }
  }
}
}  // namespace

int main() {
  const BenchmarkCase api[] = {
    {"Timer()", [] {
       return measure_api([](Timer&, double&) {
         const Timer fresh;
         asm volatile("" : : "m"(fresh));
       });
     }},
    {"reset()", [] {
       return measure_api([](Timer& tm, double&) {
         tm.reset();
         asm volatile("" : : "m"(tm));
       });
     }},
    {"steady_clock::now()", [] {
       return measure_api([](Timer&, double&) {
         const auto stamp = Clock::now().time_since_epoch().count();
         asm volatile("" : : "g"(stamp));
       });
     }},
    {"elapsed()", [] {
       return measure_api([](Timer& tm, double& sum) { sum += tm.elapsed(); });
     }},
    {"remaining(limit)", [] {
       return measure_api([](Timer& tm, double& sum) { sum += tm.remaining(LIMIT); });
     }},
    {"expired(limit)", [] {
       return measure_api([](Timer& tm, double& sum) { sum += tm.expired(LIMIT); });
     }},
    {"progress(limit)", [] {
       return measure_api([](Timer& tm, double& sum) { sum += tm.progress(LIMIT); });
     }},
    {"expired+progress", [] {
       return measure_api([](Timer& tm, double& sum) {
         const bool ended = tm.expired(LIMIT);
         const double progress = tm.progress(LIMIT);
         sum += double(ended) + progress;
       });
     }},
    {"elapsed+manual", [] {
       return measure_api([](Timer& tm, double& sum) {
         const double elapsed = tm.elapsed();
         const bool ended = elapsed >= LIMIT;
         const double progress = std::min(1.0, elapsed / LIMIT);
         sum += double(ended) + progress;
       });
     }},
  };
  const BenchmarkCase loop[] = {
    {"0", measure_search<0>},
    {"1", measure_search<1>},
    {"4", measure_search<4>},
    {"16", measure_search<16>},
    {"64", measure_search<64>},
    {"256", measure_search<256>},
    {"1024", measure_search<1024>},
  };
  std::cout << std::fixed << std::setprecision(6)
            << "limit_seconds=" << LIMIT << '\n'
            << "record,suite,condition,count,repeat,batch_ns,ns_per_item,search_checksum,time_checksum\n";
  run_suite("api", API_CALLS, api);
  run_suite("loop", ITERATIONS, loop);
  std::cout << "All search checksums agreed.\n";
}
