// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_short_brake.cpp
 * @brief `ShortBrake()` (a stop that never enables), the proved stop read-back `IsDriveOff()` in
 * parameter and register mode, and a floating identity as `NoDevice`.
 */
#include <cstdint>

#include "fixture.hpp"

using namespace tmc9660;
using namespace tmc9660_test;

namespace {

constexpr uint32_t kGdrvHwOn = 0x0300'080FU;
constexpr uint32_t kPwmOn = 0x0000'0F07U;
constexpr unsigned kCommutationMode = 4U;
constexpr unsigned kGeneralFlags = 299U;
constexpr unsigned kGdrvFlags = 300U;

Config Cfg(Mode m = Mode::Parameter) {
  return ConfigFor(m);
}

} // namespace

// Verifies: REQ-TMC9660-056
TEST_CASE("ShortBrake with DRV_EN high brakes and leaves the pin alone") {
  SpiFullRig r(Phase::Parameter, Cfg());
  REQUIRE(r.Start());
  REQUIRE(r.drv.EnableDrive(3).ok());
  const int pin_writes = r.state.drv_en_writes;
  const auto b = r.drv.ShortBrake();
  REQUIRE(b.ok());
  CHECK(b.value == StopMode::ShortBrake);
  CHECK_EQ(r.state.chip.ParamValue(kCommutationMode), 1);
  CHECK_EQ(r.state.drv_en_writes, pin_writes); // DRV_EN neither raised nor dropped
  CHECK(r.state.chip.DrvEn());
  const auto off = r.drv.IsDriveOff();
  REQUIRE(off.ok());
  CHECK(!off.value); // the low-side FETs are on
}

TEST_CASE("ShortBrake is not refused by a latched GENERAL flag, EnableDrive is") {
  UartFullRig r(Phase::Parameter, Cfg());
  REQUIRE(r.Start());
  REQUIRE(r.drv.EnableDrive(3).ok());
  r.state.chip.SetParamValue(kGeneralFlags, 1 << 19); // a warning is latched
  CHECK_EQ(r.drv.EnableDrive(3).error, Error::DeviceFault);
  const auto b = r.drv.ShortBrake();
  REQUIRE(b.ok());
  CHECK(b.value == StopMode::ShortBrake);
  CHECK_EQ(r.state.chip.ParamValue(kCommutationMode), 1);
  CHECK(r.state.chip.DrvEn());
}

// Verifies: REQ-TMC9660-056
TEST_CASE("ShortBrake with a latched gate-driver flag coasts: mode 0, DRV_EN low") {
  SpiFullRig r(Phase::Parameter, Cfg());
  REQUIRE(r.Start());
  REQUIRE(r.drv.EnableDrive(3).ok());
  r.state.chip.SetParamValue(kGdrvFlags, 1);
  const auto b = r.drv.ShortBrake();
  REQUIRE(b.ok());
  CHECK(b.value == StopMode::Coast);
  CHECK_EQ(r.state.chip.ParamValue(kCommutationMode), 0);
  CHECK(!r.state.chip.DrvEn());
}

// Verifies: REQ-TMC9660-056
TEST_CASE("ShortBrake with DRV_EN low never raises it and reports coast") {
  SpiFullRig r(Phase::Parameter, Cfg());
  REQUIRE(r.Start());
  CHECK(!r.state.chip.DrvEn());
  const auto b = r.drv.ShortBrake();
  REQUIRE(b.ok());
  CHECK(b.value == StopMode::Coast);
  CHECK(!r.state.chip.DrvEn());
  CHECK_EQ(r.state.chip.ParamValue(kCommutationMode), 0);
  CHECK_EQ(r.state.chip.energise_events, 0);
  CHECK_EQ(r.state.chip.energise_without_drv_en, 0);
  // After the driver itself dropped the pin, the brake is a coast as well.
  REQUIRE(r.drv.EnableDrive(3).ok());
  REQUIRE(r.drv.DisableDrive().ok());
  const auto again = r.drv.ShortBrake();
  REQUIRE(again.ok());
  CHECK(again.value == StopMode::Coast);
  CHECK_EQ(r.state.chip.energise_without_drv_en, 0);
}

// Verifies: REQ-TMC9660-056
TEST_CASE("After a restart with a hardware reset, DRV_EN is known low: ShortBrake coasts") {
  Config cfg = Cfg();
  cfg.hardware_reset = true;
  SpiFullRig r(Phase::Parameter, cfg);
  REQUIRE(r.Start());
  REQUIRE(r.drv.EnableDrive(3).ok());
  r.state.chip.Reset(); // unseen until the next reply
  CHECK_EQ(r.drv.GetChipId().error, Error::UnexpectedReset);
  REQUIRE(r.Start()); // the reset pulse drives DRV_EN low first
  CHECK(!r.state.chip.DrvEn());
  const auto b = r.drv.ShortBrake();
  REQUIRE(b.ok());
  CHECK(b.value == StopMode::Coast); // with DRV_EN low the low-side FETs are not driven
  CHECK_EQ(r.state.chip.ParamValue(kCommutationMode), 0);
}

TEST_CASE("ShortBrake on a port without a DRV_EN hook brakes (the pin is wired high)") {
  SpiRig r(Phase::Parameter, Cfg());
  REQUIRE(r.Start());
  const auto b = r.drv.ShortBrake();
  REQUIRE(b.ok());
  CHECK(b.value == StopMode::ShortBrake);
  CHECK_EQ(r.state.chip.ParamValue(kCommutationMode), 1);
}

// Verifies: REQ-TMC9660-056
TEST_CASE("ShortBrake: a lost write is followed by the full stop; other modes send nothing") {
  UartFullRig r(Phase::Parameter, Cfg());
  REQUIRE(r.Start());
  REQUIRE(r.drv.EnableDrive(3).ok());
  r.state.chip.Reset();
  CHECK(!r.drv.ShortBrake().ok()); // the reset is reported, not braked over
  CHECK(!r.state.chip.DrvEn());    // and the pin is down
}

// Verifies: REQ-TMC9660-056
TEST_CASE("ShortBrake outside parameter mode coasts: a stop is never refused") {
  SpiFullRig reg(Phase::Register, Cfg(Mode::Register));
  REQUIRE(reg.Start());
  REQUIRE(reg.drv.GateDriverStart(GateDriverRegConfig{}).ok());
  const auto b = reg.drv.ShortBrake();
  REQUIRE(b.ok());
  CHECK(b.value == StopMode::Coast);
  CHECK(!reg.state.chip.DrvEn());
  CHECK_EQ(reg.state.chip.RegValue(regs::MCC_GDRV_HW) & kGdrvHwOn, 0U);
  // Not initialised (a reset was seen): the pin drops and the stop is still sent.
  SpiFullRig lost(Phase::Parameter, Cfg());
  REQUIRE(lost.Start());
  REQUIRE(lost.drv.EnableDrive(3).ok());
  lost.state.chip.Reset();
  lost.state.chip.SetParamValue(kCommutationMode, 3);
  CHECK(!lost.drv.SetParam(Param::MAX_TORQUE, 1).ok()); // the reset is seen
  const auto c = lost.drv.ShortBrake();
  REQUIRE(c.ok());
  CHECK(c.value == StopMode::Coast);
  CHECK(!lost.state.chip.DrvEn());
  CHECK_EQ(lost.state.chip.ParamValue(kCommutationMode), 0);
}

// Verifies: REQ-TMC9660-057
TEST_CASE("IsDriveOff in parameter mode reads COMMUTATION_MODE") {
  SpiFullRig r(Phase::Parameter, Cfg());
  REQUIRE(r.Start());
  REQUIRE(r.drv.IsDriveOff().ok());
  CHECK(r.drv.IsDriveOff().value);
  REQUIRE(r.drv.EnableDrive(3).ok());
  CHECK(!r.drv.IsDriveOff().value);
  REQUIRE(r.drv.DisableDrive().ok());
  CHECK(r.drv.IsDriveOff().value);
  r.state.chip.Reset();
  CHECK(!r.drv.IsDriveOff().ok()); // a reset is an error, never "off"
}

// Verifies: REQ-TMC9660-057
TEST_CASE("IsDriveOff in register mode proves both energising registers clear") {
  SpiFullRig r(Phase::Register, Cfg(Mode::Register));
  REQUIRE(r.Start());
  REQUIRE(r.drv.IsDriveOff().ok());
  CHECK(r.drv.IsDriveOff().value);
  r.state.chip.SetRegValue(regs::MCC_GDRV_HW, kGdrvHwOn);
  CHECK(!r.drv.IsDriveOff().value);
  r.state.chip.SetRegValue(regs::MCC_GDRV_HW, 0U);
  r.state.chip.SetRegValue(regs::MCC_PWM_CONFIG, kPwmOn);
  CHECK(!r.drv.IsDriveOff().value);
  REQUIRE(r.drv.DisableDrive().ok());
  CHECK(r.drv.IsDriveOff().value);
  r.state.fail_transfer = r.state.transfers; // a failed read is an error, never "off"
  CHECK(!r.drv.IsDriveOff().ok());
}

// Verifies: REQ-TMC9660-057
TEST_CASE("IsDriveOff needs an initialised driver in both modes") {
  SpiFullRig p(Phase::Parameter, Cfg());
  CHECK_EQ(p.drv.IsDriveOff().error, Error::NotInitialized);
  SpiFullRig r(Phase::Register, Cfg(Mode::Register));
  CHECK_EQ(r.drv.IsDriveOff().error, Error::NotInitialized);
}

TEST_CASE("IsDriveOff in the bootloader is WrongMode") {
  SpiRig r(Phase::Bootloader, Cfg(Mode::Bootloader));
  REQUIRE(r.Start());
  CHECK_EQ(r.drv.IsDriveOff().error, Error::WrongMode);
}

// Verifies: REQ-TMC9660-048
TEST_CASE("A floating identity is NoDevice, another part's identity is DeviceIdMismatch") {
  for (const uint32_t id : {0x0U, 0xFFFF'FFFFU}) {
    SpiRig bl(Phase::Bootloader, Cfg(Mode::Bootloader));
    bl.state.chip.chip_id = id;
    CHECK_EQ(bl.drv.EnsureInitialized().error, Error::NoDevice);
    CHECK(!bl.drv.IsInitialized());
    SpiFullRig param(Phase::Parameter, Cfg());
    param.state.chip.chip_id = id;
    CHECK_EQ(param.drv.EnsureInitialized().error, Error::NoDevice);
    // A UART frame is checked: a valid reply with this identity is a device that answered.
    UartFullRig uart(Phase::Parameter, Cfg());
    uart.state.chip.chip_id = id;
    CHECK_EQ(uart.drv.EnsureInitialized().error, Error::DeviceIdMismatch);
    SpiRig reg(Phase::Register, Cfg(Mode::Register));
    reg.state.chip.SetRegValue(regs::MCC_INFO_CHIP, id);
    CHECK_EQ(reg.drv.EnsureInitialized().error, Error::NoDevice);
  }
  SpiRig other(Phase::Bootloader, Cfg(Mode::Bootloader));
  other.state.chip.chip_id = 0x1234U;
  CHECK_EQ(other.drv.EnsureInitialized().error, Error::DeviceIdMismatch);
}

TEST_CASE("A UART line whose every reply fails its checksum is NoDevice at the boot wait") {
  Config c = Cfg();
  c.boot_timeout_ms = 30;
  c.hardware_reset = true; // the boot wait polls the identity
  UartFullRig r(Phase::Parameter, c);
  r.state.chip.corrupt_uart_reply = true;
  CHECK_EQ(r.drv.EnsureInitialized().error, Error::NoDevice);
}

TEST_CASE("NoDevice needs every boot-wait poll garbled: an early silent poll keeps Timeout") {
  Config c = Cfg();
  c.boot_timeout_ms = 2000;
  c.hardware_reset = true;
  UartFullRig r(Phase::Parameter, c);
  r.state.wake_us = 150'000;              // the first polls get no reply (a chip still booting)
  r.state.chip.corrupt_uart_reply = true; // the later ones are garbled
  CHECK_EQ(r.drv.EnsureInitialized().error, Error::Timeout);
}

TEST_CASE("A chip that answers with another identity at every poll stays DeviceIdMismatch") {
  Config c = Cfg();
  c.boot_timeout_ms = 500;
  c.hardware_reset = true;
  UartFullRig r(Phase::Parameter, c);
  r.state.chip.chip_id = 0x1234U;
  CHECK_EQ(r.drv.EnsureInitialized().error, Error::DeviceIdMismatch);
}
