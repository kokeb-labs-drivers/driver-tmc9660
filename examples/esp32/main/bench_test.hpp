// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file bench_test.hpp
 * @brief The bench test of docs/bench-rig.md: it runs the driver in parameter mode on a real chip
 * and prints one line per requirement that the rig can show.
 *
 * No ESP-IDF in here: everything it needs of the board is a `Board` (below), so
 * tests/bench_test_check.cpp runs the same steps on the host against the chip model and proves that
 * a good chip passes and a broken rig fails.
 *
 * Output, one line per result:
 *
 *     BENCH <requirement> <PASS|FAIL|SKIP> <hw|mcu> <what was checked>
 *
 * `hw` is decided by the DRV_EN level, a value the chip reads back or a fault the operator makes.
 * `mcu` is the driver's logic run on the target, seen through its port calls; a failing transfer is
 * simulated there.
 *
 * `Board` has: a type `Port` (the SPI port, with `GpioSet` and `GpioGet`), `Port& Hw()`, `bool
 * SenseDrvEn(bool& high)` (the level on the DRV_EN pin, read back), `bool Ask(BenchStep)` (false
 * when the operator skips the step) and `void Print(const char* line)`.
 *
 * No motor and no bridge supply are connected: the only mode it enables is the low-side brake.
 */
#ifndef TMC9660_BENCH_TEST_HPP
#define TMC9660_BENCH_TEST_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "tmc9660.hpp"

/// What the operator does when asked.
enum class BenchStep : uint8_t {
  DisconnectSdo, ///< Take the SDO (MISO) wire off.
  ReconnectSdo,  ///< Put it back.
  PullFaultnLow, ///< Connect FAULTN to GND.
  ReleaseFaultn, ///< Remove that connection.
  PowerCycle     ///< Power the chip off and on again, leaving the microcontroller running.
};

/// The driver's port: the board's, counting the calls and able to fail one transfer.
template <typename Board>
class BenchPort : public tmc9660::SpiInterface<BenchPort<Board>> {
public:
  explicit BenchPort(Board& board) noexcept : board_(board) {}

  bool EnsureInitialized() noexcept {
    ++calls;
    return board_.Hw().EnsureInitialized();
  }
  bool Transfer(const uint8_t* tx, uint8_t* rx, std::size_t len) noexcept {
    ++calls;
    const int index = transfers++;
    if (index == fail_transfer) {
      return false;
    }
    return board_.Hw().Transfer(tx, rx, len);
  }
  void DelayUs(uint32_t us) noexcept {
    board_.Hw().DelayUs(us);
  }
  bool GpioSet(tmc9660::CtrlPin pin, tmc9660::GpioSignal signal) noexcept {
    ++calls;
    if (pin == tmc9660::CtrlPin::DrvEn) {
      if (signal == tmc9660::GpioSignal::ACTIVE) {
        transfers_at_raise = transfers;
        ++raises;
      }
    } else if ((pin == tmc9660::CtrlPin::Reset) && (signal == tmc9660::GpioSignal::ACTIVE)) {
      bool high = true;
      drv_en_low_at_reset = board_.SenseDrvEn(high) && !high;
    } else {
      // Another pin, or RSTN released.
    }
    return board_.Hw().GpioSet(pin, signal);
  }
  bool GpioGet(tmc9660::CtrlPin pin, bool& high) noexcept {
    ++calls;
    return board_.Hw().GpioGet(pin, high);
  }

  int calls = 0;     ///< Every hook call but the delays.
  int transfers = 0; ///< SPI transfers.
  int raises = 0;    ///< DRV_EN switch-ons.
  int transfers_at_raise = -1;
  int fail_transfer = -1;           ///< Fail the transfer with this index.
  bool drv_en_low_at_reset = false; ///< DRV_EN read low when RSTN was asserted.

private:
  Board& board_;
};

/// The steps. `Run()` returns the number of FAIL lines.
template <typename Board>
class BenchTest {
  using Port = BenchPort<Board>;
  using Chip = tmc9660::TMC9660<Port>;
  using Error = tmc9660::Error;
  using Param = tmc9660::Param;

public:
  explicit BenchTest(Board& board) noexcept : board_(board), port_(board) {}

  int Run(const char* commit) noexcept {
    std::array<char, 160> line{};
    std::snprintf(line.data(), line.size(), "BENCH START driver=%s commit=%s part=TMC9660",
                  tmc9660::GetDriverVersion(), commit);
    board_.Print(line.data());
    beforeStart();
    wiring();
    if (start()) {
      refusals();
      drive();
      faults();
    }
    hardwareReset();
    std::snprintf(line.data(), line.size(), "BENCH END pass=%d fail=%d skip=%d", pass_, fail_,
                  skip_);
    board_.Print(line.data());
    return fail_;
  }

private:
  static constexpr const char* kHw = "hw";
  static constexpr const char* kMcu = "mcu";
  static constexpr uint8_t kBrakeMode = 1U; ///< SYSTEM_OFF_LOW_SIDE_FETS_ON.

  static tmc9660::Config config() noexcept {
    tmc9660::Config c{};
    c.mode = tmc9660::Mode::Parameter;
    c.faultn_is_reset = true;
    return c;
  }

  void report(int requirement, bool ok, const char* kind, const char* what) noexcept {
    std::array<char, 200> line{};
    std::snprintf(line.data(), line.size(), "BENCH REQ-TMC9660-%03d %s %s %s", requirement,
                  ok ? "PASS" : "FAIL", kind, what);
    board_.Print(line.data());
    (ok ? pass_ : fail_) += 1;
  }
  void skip(int requirement, const char* kind) noexcept {
    std::array<char, 80> line{};
    std::snprintf(line.data(), line.size(), "BENCH REQ-TMC9660-%03d SKIP %s", requirement, kind);
    board_.Print(line.data());
    ++skip_;
  }

  bool drvEn(bool level) noexcept {
    bool high = !level;
    return board_.SenseDrvEn(high) && (high == level);
  }
  static int64_t commutation(Chip& chip) noexcept {
    const auto r = chip.GetParam(Param::COMMUTATION_MODE);
    return r.ok() ? r.value : -1;
  }

  void beforeStart() noexcept {
    const int calls = port_.calls;
    Chip chip(port_, config());
    report(47, port_.calls == calls, kMcu, "the constructor made no port call");
    tmc9660::Config bad = config();
    bad.boot_timeout_ms = 0U;
    Chip other(port_, bad);
    const bool refused = other.EnsureInitialized().error == Error::InvalidArgument;
    report(47, refused && (port_.calls == calls), kMcu, "an invalid Config: no port call");
    const bool none = (chip.EnableDrive(kBrakeMode).error == Error::NotInitialized) &&
                      (chip.GetParam(Param::MOTOR_TYPE).error == Error::NotInitialized) &&
                      (chip.Service().error == Error::NotInitialized);
    report(47, none && (port_.calls == calls), kMcu, "before the start: NotInitialized, no call");
  }

  void wiring() noexcept {
    if (!board_.Ask(BenchStep::DisconnectSdo)) {
      skip(48, kHw);
      return;
    }
    Chip chip(port_, config());
    const auto dead = chip.EnsureInitialized();
    const bool refused = !dead.ok() && !chip.IsInitialized();
    if (!board_.Ask(BenchStep::ReconnectSdo)) {
      skip(48, kHw);
      return;
    }
    const bool back = chip.EnsureInitialized().ok();
    report(48, refused && back, kHw, "no SDO: no start; SDO back: started");
  }

  bool start() noexcept {
    const int raises = port_.raises;
    const bool started = chip_.EnsureInitialized().ok();
    report(49, started && (port_.raises == raises) && drvEn(false) && (commutation(chip_) == 0),
           kHw, "after the start DRV_EN is low and COMMUTATION_MODE is 0");
    // The other TMCL layout: the chip answers it with an error status, so the start is refused.
    tmc9660::Config other = config();
    other.quirks.tmcl_layout = tmc9660::TmclLayout::TypeHigh;
    Chip wrong(port_, other);
    const Error e = wrong.EnsureInitialized().error;
    report(48, started && (e == Error::Refused), kMcu,
           "a layout the chip does not answer: Refused");
    return started;
  }

  void refusals() noexcept {
    const int transfers = port_.transfers;
    const bool range = (chip_.EnableDrive(0U).error == Error::InvalidArgument) &&
                       (chip_.EnableDrive(255U).error == Error::InvalidArgument);
    report(50, range && (port_.transfers == transfers), kMcu, "EnableDrive(0 and 255): no frame");
    const std::array<tmc9660::TmclInstruction, 1> script{
        {{tmc9660::Tmcl::Sap, 4U, 0U, 3}}}; // SAP COMMUTATION_MODE 3
    const bool only = (chip_.SetParam(Param::COMMUTATION_MODE, 3).error == Error::Refused) &&
                      (chip_.ScriptDownload(script).error == Error::Refused);
    report(52, only && (port_.transfers == transfers), kMcu,
           "SetParam and a script may not leave System off: no frame");
    const bool idle = chip_.SetParam(Param::IDLE_MOTOR_PWM_BEHAVIOR, 0).error == Error::Refused;
    report(59, idle && (port_.transfers == transfers), kMcu,
           "IDLE_MOTOR_PWM_BEHAVIOR 0 is refused: no frame");
    const bool param = chip_.SetParam(Param::MAX_TORQUE, -1).error == Error::InvalidArgument;
    report(59, param && (port_.transfers == transfers), kMcu, "MAX_TORQUE -1: no frame");
    const bool nack = chip_.ReadRawParam(0x0FFFU).error == Error::Nack;
    report(63, nack && (chip_.GetLastReply().status != 100U), kMcu,
           "a parameter the chip does not have: Nack");
    port_.fail_transfer = port_.transfers;
    const auto lost = chip_.GetParam(Param::MAX_TORQUE);
    report(63, (lost.error == Error::Bus) && (lost.value == 0), kMcu,
           "a failed transfer: Bus and no value");
    // The first transfer of EnableDrive reads a fault word; fail it.
    const int raises = port_.raises;
    port_.fail_transfer = port_.transfers;
    const bool unread = !chip_.EnableDrive(kBrakeMode).ok();
    report(50, unread && (port_.raises == raises) && drvEn(false), kMcu,
           "a fault word that cannot be read: DRV_EN stays low");
    port_.fail_transfer = -1;
  }

  void drive() noexcept {
    // The frames of one EnableDrive, to know where the commutation write is.
    const int first = port_.transfers;
    const bool enabled = chip_.EnableDrive(kBrakeMode).ok();
    const int frames = port_.transfers - first;
    const int before_raise = port_.transfers_at_raise - first;
    report(50,
           enabled && (before_raise > 0) && (before_raise < frames) && drvEn(true) &&
               (commutation(chip_) == kBrakeMode),
           kHw, "flags read, then DRV_EN high, then the commutation mode");
    const auto running = chip_.IsDriveOff();
    const auto brake = chip_.ShortBrake();
    const bool braking =
        brake.ok() && (brake.value == tmc9660::StopMode::ShortBrake) && drvEn(true);
    const int raises = port_.raises;
    const bool stopped = chip_.DisableDrive().ok() && drvEn(false) && (commutation(chip_) == 0);
    report(54, stopped, kHw, "DisableDrive: DRV_EN low and COMMUTATION_MODE 0");
    const auto off = chip_.IsDriveOff();
    report(57, running.ok() && !running.value && off.ok() && off.value, kHw,
           "IsDriveOff: false while braking, true after the stop");
    const auto coast = chip_.ShortBrake();
    report(56,
           braking && coast.ok() && (coast.value == tmc9660::StopMode::Coast) &&
               (port_.raises == (raises)) && drvEn(false),
           kHw, "ShortBrake: brakes with DRV_EN high, coasts with it low");
    // A failure in the write that energises: the frame after the flag reads and their replies.
    port_.fail_transfer = port_.transfers + before_raise + 1;
    const bool failed = !chip_.EnableDrive(kBrakeMode).ok();
    port_.fail_transfer = -1;
    report(51, failed && drvEn(false) && (commutation(chip_) == 0), kMcu,
           "a lost commutation write: stopped");
    const bool on = chip_.EnableDrive(kBrakeMode).ok();
    const auto type = chip_.GetParam(Param::MOTOR_TYPE);
    const bool locked = type.ok() &&
                        (chip_.SetParam(Param::MOTOR_TYPE, type.value).error == Error::Refused) &&
                        (chip_.FactoryDefault(false).error == Error::Refused);
    report(60, on && locked, kHw, "driving: MOTOR_TYPE and FactoryDefault are refused");
    const bool down = chip_.Deinitialize().ok() && drvEn(false) && !chip_.IsInitialized();
    const bool again = chip_.EnsureInitialized().ok() && (commutation(chip_) == 0);
    report(54, down && again, kHw, "Deinitialize: drive off, driver uninitialised");
  }

  void faults() noexcept {
    if (!board_.Ask(BenchStep::PullFaultnLow)) {
      skip(58, kHw);
    } else {
      const Error e = chip_.Service().error;
      const bool released = board_.Ask(BenchStep::ReleaseFaultn);
      report(58, released && (e == Error::UnexpectedReset) && !chip_.IsInitialized(), kHw,
             "FAULTN low: Service() says UnexpectedReset");
      static_cast<void>(chip_.DisableDrive());
      static_cast<void>(chip_.EnsureInitialized());
    }
    if (!chip_.IsInitialized() || !board_.Ask(BenchStep::PowerCycle)) {
      skip(58, kHw);
      return;
    }
    const Error seen = chip_.GetParam(Param::MOTOR_TYPE).error;
    const int transfers = port_.transfers;
    const Error after = chip_.SetParam(Param::MAX_TORQUE, 0).error;
    report(58,
           (seen == Error::UnexpectedReset) && (after == Error::NotInitialized) &&
               (port_.transfers == transfers),
           kHw, "a power cycle is seen; no write follows");
    static_cast<void>(chip_.DisableDrive());
  }

  void hardwareReset() noexcept {
    tmc9660::Config c = config();
    c.hardware_reset = true;
    c.boot_timeout_ms = 200U;
    Chip chip(port_, c);
    static_cast<void>(port_.GpioSet(tmc9660::CtrlPin::DrvEn, tmc9660::GpioSignal::ACTIVE));
    port_.drv_en_low_at_reset = false;
    // The chip restarts in what its OTP names, so the start itself may not succeed.
    static_cast<void>(chip.EnsureInitialized());
    report(49, port_.drv_en_low_at_reset && drvEn(false), kHw,
           "DRV_EN is low when RSTN is asserted and afterwards");
    static_cast<void>(chip.DisableDrive());
  }

  Board& board_;
  Port port_;
  Chip chip_{port_, config()};
  int pass_ = 0;
  int fail_ = 0;
  int skip_ = 0;
};

#endif // TMC9660_BENCH_TEST_HPP
