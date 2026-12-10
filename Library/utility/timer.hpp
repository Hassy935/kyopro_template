#pragma once
#include <Library/core/common_setting.hpp>

class Timer {
  using Clock = std::chrono::steady_clock;
  Clock::time_point start;

public:
  Timer() : start(Clock::now()) {}

  void reset() {
    start = Clock::now();
  }

  double elapsed() const {
    return std::chrono::duration<double>(
      Clock::now() - start
    ).count();
  }

  double remaining(double limit) const {
    assert(std::isfinite(limit) && limit > 0);
    return std::max(0.0, limit - elapsed());
  }

  bool expired(double limit) const {
    assert(std::isfinite(limit) && limit > 0);
    return elapsed() >= limit;
  }

  double progress(double limit) const {
    assert(std::isfinite(limit) && limit > 0);
    return std::min(1.0, elapsed() / limit);
  }
};

using timer = Timer;
