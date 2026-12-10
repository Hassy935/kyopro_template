#include <Library/utility/timer.hpp>

namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

static_assert(std::same_as<Timer, timer>);
static_assert(Clock::is_steady);

struct StartBounds {
  Clock::time_point before;
  Clock::time_point after;
};

void check(bool ok, const char* label) {
  if (ok) return;
  std::cerr << "[FAIL] " << label << '\n';
  std::exit(1);
}

double seconds(Clock::duration duration) {
  return std::chrono::duration<double>(duration).count();
}

void wait_until(Clock::time_point target) {
  // スリープの実時間を仮定せず，ループ回数と待機期限を制限する．
  const auto deadline = Clock::now() + 2s;
  for (int i = 0; i < 1000; ++i) {
    const auto now = Clock::now();
    if (now >= target) return;
    if (now >= deadline) break;
    std::this_thread::sleep_for(1ms);
  }
  check(Clock::now() >= target, "clock did not reach the wait target");
}

template<class Read, class Expected>
void check_query(StartBounds start, Read read, Expected expected, const char* label) {
  const auto before = Clock::now();
  const auto actual = read();
  const auto after = Clock::now();
  const auto low = expected(seconds(before - start.after));
  const auto high = expected(seconds(after - start.before));
  check(std::min(low, high) <= actual && actual <= std::max(low, high), label);
}

void check_elapsed(const Timer& tm, StartBounds start, const char* label) {
  check_query(start, [&] { return tm.elapsed(); }, [](double t) { return t; }, label);
}

void check_limits(const Timer& tm, StartBounds start) {
  constexpr double SHORT_LIMIT = 0.005;
  constexpr double LONG_LIMIT = 86'400.0;
  wait_until(start.after + 10ms);

  check(tm.remaining(SHORT_LIMIT) == 0.0, "remaining clips at zero after expiry");
  check(tm.expired(SHORT_LIMIT), "expired after the short limit");
  check(tm.progress(SHORT_LIMIT) == 1.0, "progress clips at one after expiry");
  check(!tm.expired(LONG_LIMIT), "not expired before the long limit");
  const double remaining = tm.remaining(LONG_LIMIT);
  const double progress = tm.progress(LONG_LIMIT);
  check(0.0 < remaining && remaining <= LONG_LIMIT, "remaining in range before expiry");
  check(0.0 <= progress && progress < 1.0, "progress in range before expiry");

  for (double limit : {SHORT_LIMIT, 2.0 * tm.elapsed(), LONG_LIMIT}) {
    check_query(start, [&] { return tm.remaining(limit); },
                [=](double t) { return std::max(0.0, limit - t); }, "remaining within clock bounds");
    check_query(start, [&] { return tm.expired(limit); },
                [=](double t) { return t >= limit; }, "expired within clock bounds");
    check_query(start, [&] { return tm.progress(limit); },
                [=](double t) { return std::min(1.0, t / limit); }, "progress within clock bounds");
  }
}
}  // namespace

int main() {
  const auto before = Clock::now();
  timer tm;
  const StartBounds original{before, Clock::now()};
  double previous = tm.elapsed();
  check(previous >= 0.0, "elapsed is initially nonnegative");
  for (int i = 0; i < 128; ++i) {
    const double current = tm.elapsed();
    check(previous <= current, "elapsed is nondecreasing");
    previous = current;
  }
  check_elapsed(tm, original, "construction time is within clock bounds");
  check_limits(tm, original);

  const auto other_before = Clock::now();
  const Timer other;
  const StartBounds other_start{other_before, Clock::now()};
  const Timer copied = tm;
  Timer assigned;
  assigned = tm;
  wait_until(other_start.after + 10ms);

  const auto reset_before = Clock::now();
  tm.reset();
  const StartBounds reset{reset_before, Clock::now()};
  check_elapsed(tm, reset, "reset updates the start time");
  check_elapsed(other, other_start, "other instance retains its own start time");
  check_elapsed(copied, original, "copy retains the original start time after a reset");
  check_elapsed(assigned, original, "assignment copies the original start time");
  check_limits(other, other_start);
  std::cout << "timer: all tests passed\n";
}
