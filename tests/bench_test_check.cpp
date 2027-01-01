// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file bench_test_check.cpp
 * @brief The bench test (examples/esp32/main/bench_test.hpp) run on the host against the chip
 * model: a good chip passes every step, a broken rig fails the step that looks at it.
 */
#include <cstdio>
#include <string>

#include "bench_test.hpp"
#include "mock_tmc9660_bus.hpp"

using namespace tmc9660_test;

namespace {

/// What is wrong with the rig.
enum class Broken : uint8_t { Nothing, DrvEnStuckHigh, SdoAlwaysThere, NoFaultn, NoPowerCycle };

struct Board {
  using Port = SpiFull;
  BusState state;
  Port port{state};
  Broken broken{Broken::Nothing};
  std::string log;

  explicit Board(Broken b) : broken(b) {
    state.chip.BootInto(Phase::Parameter);
    state.chip.SetDrvEn(false);
  }
  Port& Hw() noexcept {
    return port;
  }
  bool SenseDrvEn(bool& high) const noexcept {
    high = (broken == Broken::DrvEnStuckHigh) || state.chip.DrvEn();
    return true;
  }
  bool Ask(BenchStep step) noexcept {
    if (step == BenchStep::DisconnectSdo) {
      state.fail_transfer = (broken == Broken::SdoAlwaysThere) ? -1 : state.transfers;
      state.fail_span = 1'000'000;
    } else if (step == BenchStep::ReconnectSdo) {
      state.fail_transfer = -1;
    } else if (step == BenchStep::PullFaultnLow) {
      state.faultn_high = (broken == Broken::NoFaultn);
    } else if (step == BenchStep::ReleaseFaultn) {
      state.faultn_high = true;
    } else if (broken != Broken::NoPowerCycle) {
      state.chip.Reset();
    } else {
      // The operator did not cycle the power.
    }
    return true;
  }
  void Print(const char* line) {
    log += line;
    log += '\n';
    std::printf("%s\n", line);
  }
};

/// The step whose text starts with `step` has a FAIL line.
bool Failed(const std::string& log, const char* step) {
  return log.find(std::string(" FAIL hw ") + step) != std::string::npos;
}

} // namespace

int main() {
  int bad = 0;
  const auto expect = [&bad](bool ok, const char* what) {
    if (!ok) {
      ++bad;
      std::printf("bench_test_check: %s\n", what);
    }
  };
  {
    Board board(Broken::Nothing);
    BenchTest<Board> test(board);
    expect(test.Run("host") == 0, "a good chip fails a step");
    expect(board.log.find("pass=23 fail=0 skip=0") != std::string::npos, "a step is missing");
  }
  const struct {
    Broken broken;
    const char* step;
  } cases[] = {{Broken::DrvEnStuckHigh, "DisableDrive: "},
               {Broken::SdoAlwaysThere, "no SDO: "},
               {Broken::NoFaultn, "FAULTN low: "},
               {Broken::NoPowerCycle, "a power cycle is seen"}};
  for (const auto& c : cases) {
    Board board(c.broken);
    BenchTest<Board> test(board);
    static_cast<void>(test.Run("host"));
    expect(Failed(board.log, c.step), c.step);
  }
  return (bad == 0) ? 0 : 1;
}
