// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_requirements.cpp
 * @brief Safety requirements of docs/requirements.yml that need a test of their own: a start never
 * energises, the fault check comes before DRV_EN, and a failed call hands back no value.
 */
#include <type_traits>

#include "fixture.hpp"

using namespace tmc9660;
using namespace tmc9660_test;

static_assert(std::is_nothrow_constructible_v<TMC9660<SpiMin>, SpiMin&, const Config&>);

// Verifies: REQ-TMC9660-001, REQ-TMC9660-002
TEST_CASE("The constructor keeps the Config and calls nothing; a bad Config is never sent") {
  Config c = ConfigFor(Mode::Parameter);
  c.boot_timeout_ms = 0;
  SpiRig r(Phase::Parameter, c);
  CHECK_EQ(r.drv.GetConfig().boot_timeout_ms, 0U);
  CHECK_EQ(r.state.bus_up_calls, 0);
  CHECK_EQ(r.drv.EnsureInitialized().error, Error::InvalidArgument);
  CHECK_EQ(r.state.bus_up_calls, 0);
  CHECK_EQ(r.state.transfers, 0);
  Config even = ConfigFor(Mode::Parameter);
  even.device_address = 2;
  UartRig u(Phase::Parameter, even);
  CHECK_EQ(u.drv.EnsureInitialized().error, Error::InvalidArgument);
  CHECK_EQ(u.state.transfers, 0);
}

// Verifies: REQ-TMC9660-006
TEST_CASE("A start energises nothing, in every mode, with and without a hardware reset") {
  for (const bool reset : {false, true}) {
    for (const Mode mode : {Mode::Bootloader, Mode::Parameter, Mode::Register}) {
      Config c = ConfigFor(mode);
      c.hardware_reset = reset;
      Phase phase = Phase::Parameter;
      if (mode == Mode::Bootloader) {
        phase = Phase::Bootloader;
      } else if (mode == Mode::Register) {
        phase = Phase::Register;
      }
      SpiFullRig r(phase, c);
      // With the pulse the chip restarts in the bootloader; only that mode still answers.
      const bool started = r.drv.EnsureInitialized().ok();
      CHECK(started || (reset && (mode != Mode::Bootloader)));
      CHECK(!r.state.chip.DrvEn());
      CHECK(r.state.pin_levels[static_cast<std::size_t>(CtrlPin::DrvEn)] != 1);
      CHECK_EQ(r.state.chip.energise_events, 0);
    }
  }
}

// Verifies: REQ-TMC9660-009, REQ-TMC9660-010
TEST_CASE("EnableDrive checks both fault words before it touches DRV_EN") {
  for (const unsigned flags : {299U, 300U}) {
    SpiFullRig r(Phase::Parameter, ConfigFor(Mode::Parameter));
    REQUIRE(r.Start());
    r.state.chip.SetParamValue(flags, 1);
    const int pins = r.state.pin_calls;
    CHECK_EQ(r.drv.EnableDrive(3).error, Error::DeviceFault);
    CHECK_EQ(r.state.pin_calls, pins);
    CHECK_EQ(r.state.chip.ParamValue(4), 0);
    r.state.chip.SetParamValue(flags, 0);
    CHECK(r.drv.EnableDrive(3).ok());
    CHECK_EQ(r.state.chip.energise_without_drv_en, 0);
  }
}

// Verifies: REQ-TMC9660-042
TEST_CASE("A failed transfer is Bus and the call returns no value") {
  SpiRig p(Phase::Parameter, ConfigFor(Mode::Parameter));
  REQUIRE(p.Start());
  p.state.chip.SetParamValue(4, 3);
  p.state.fail_transfer = p.state.transfers;
  const auto v = p.drv.GetParam(Param::COMMUTATION_MODE);
  CHECK_EQ(v.error, Error::Bus);
  CHECK_EQ(v.value, 0);
  SpiRig g(Phase::Register, ConfigFor(Mode::Register));
  REQUIRE(g.Start());
  g.state.fail_transfer = g.state.transfers;
  const auto reg = g.drv.ReadReg(regs::MCC_INFO_CHIP);
  CHECK_EQ(reg.error, Error::Bus);
  CHECK_EQ(reg.value, 0U);
}
