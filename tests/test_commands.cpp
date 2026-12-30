// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_commands.cpp
 * @brief The parameter-mode commands: the operation, type, motor and value each call puts on the
 * wire (Table 18 of the parameter mode manual) and the last argument it takes.
 */
#include "fixture.hpp"

using namespace tmc9660;
using namespace tmc9660_test;

namespace {

/// The last UART request is `op` with this type, motor or bank and value.
bool Sent(const UartRig& r, uint8_t op, uint16_t type, uint8_t motor, uint32_t value) {
  const auto& t = r.state.last_tx;
  const uint32_t wire_value = (static_cast<uint32_t>(t[4]) << 24U) |
                              (static_cast<uint32_t>(t[5]) << 16U) |
                              (static_cast<uint32_t>(t[6]) << 8U) | static_cast<uint32_t>(t[7]);
  return (t[1] == op) && (t[2] == static_cast<uint8_t>(type)) &&
         (t[3] == static_cast<uint8_t>((static_cast<uint32_t>(motor) << 4U) |
                                       (static_cast<uint32_t>(type) >> 8U))) &&
         (wire_value == value);
}

struct ParameterRig : UartRig {
  ParameterRig() : UartRig(Phase::Parameter, ConfigFor(Mode::Parameter)) {
    state.chip.knobs.tmcl_wire = TmclWire::MotorHigh;
  }
};

/// `call` fails with `InvalidArgument` and nothing reaches the bus.
template <typename Call>
bool Refused(ParameterRig& r, Call call) {
  const int before = r.state.transfers;
  return (call().error == Error::InvalidArgument) && (r.state.transfers == before);
}

} // namespace

TEST_CASE("Identity, I/O and reference search send their TMCL operation") {
  ParameterRig r;
  REQUIRE(r.Start());
  CHECK(r.drv.GetChipId().ok());
  CHECK(Sent(r, 157, 0, 0, 0));
  CHECK_EQ(r.drv.GetVersion().value, 0x00010000U);
  CHECK(Sent(r, 157, 1, 0, 0));
  CHECK(r.drv.SetIo(18, true).ok());
  CHECK(Sent(r, 14, 18, 0, 1));
  CHECK(r.drv.SetIo(0, false).ok());
  CHECK(Sent(r, 14, 0, 0, 0));
  CHECK_EQ(r.drv.GetIo(18, false).value, 1);
  CHECK(Sent(r, 15, 18, 0, 0));
  CHECK_EQ(r.drv.GetIo(2, true).value, 1234);
  CHECK(Sent(r, 15, 2, 1, 0));
  CHECK_EQ(r.drv.ReferenceSearchCommand(ReferenceSearch::Start).value, 1);
  CHECK(Sent(r, 13, 0, 0, 0));
  CHECK(r.drv.ReferenceSearchCommand(ReferenceSearch::Stop).ok());
  CHECK(Sent(r, 13, 1, 0, 0));
  CHECK_EQ(r.drv.ReferenceSearchCommand(ReferenceSearch::Status).value, 0);
  CHECK(Sent(r, 13, 2, 0, 0));
  CHECK(Refused(r, [&] { return r.drv.SetIo(19, true); }));
  CHECK(Refused(r, [&] { return r.drv.GetIo(19, false); }));
  CHECK(Refused(r, [&] { return r.drv.ReferenceSearchCommand(ut::RawEnum<ReferenceSearch>(3U)); }));
}

TEST_CASE("Script control sends its TMCL operation") {
  ParameterRig r;
  REQUIRE(r.Start());
  CHECK(r.drv.ScriptRun(true, 0x123U).ok());
  CHECK(Sent(r, 129, 1, 0, 0x123U));
  CHECK_EQ(r.drv.ScriptStatus().value, 1);
  CHECK(Sent(r, 135, 0, 0, 0));
  CHECK(r.drv.ScriptRun(false, 0x123U).ok());
  CHECK(Sent(r, 129, 0, 0, 0));
  CHECK(r.drv.ScriptStop().ok());
  CHECK(Sent(r, 128, 0, 0, 0));
  CHECK_EQ(r.drv.ScriptStatus().value, 0);
  CHECK(r.drv.ScriptStep().ok());
  CHECK(Sent(r, 130, 0, 0, 0));
  CHECK(r.drv.ScriptReset().ok());
  CHECK(Sent(r, 131, 0, 0, 0));
  CHECK_EQ(r.drv.ScriptReadMem(7U).value, 0x1234'0007U);
  CHECK(Sent(r, 134, 0, 0, 7U));
}

TEST_CASE("Parameter, global and store calls: wire layout and last motor, type and number") {
  ParameterRig r;
  REQUIRE(r.Start());
  CHECK(r.drv.GetParam(Param::GENERAL_ERROR_FLAGS, 0U).ok());
  CHECK(Sent(r, 6, 299, 0, 0));
  CHECK(r.drv.GetParam(Param::MOTOR_TYPE, 15U).ok());
  CHECK(Sent(r, 6, 0, 15, 0));
  CHECK(r.drv.ReadRawParam(0x0FFFU, 15U).error != Error::InvalidArgument);
  CHECK(Sent(r, 6, 0x0FFF, 15, 0));
  CHECK(r.drv.SetParam(Param::OUTPUT_VOLTAGE_LIMIT, 100, 15U).ok());
  CHECK(Sent(r, 5, 5, 15, 100));
  CHECK(r.drv.StoreParams().ok());
  CHECK(Sent(r, 7, 0x0FFF, 15, 0xFFFF'FFFFU));
  CHECK(r.drv.FactoryDefault(true).ok());
  CHECK(Sent(r, 137, 0, 0, 0));
  CHECK(r.drv.SetGlobal(GlobalBank::UserVars, 1U, -5).ok());
  CHECK(Sent(r, 9, 1, 2, 0xFFFF'FFFBU));
  CHECK_EQ(r.drv.GetGlobal(GlobalBank::UserVars, 1U).value, -5);
  CHECK(Sent(r, 10, 1, 2, 0));
  CHECK(Refused(r, [&] { return r.drv.GetParam(Param::MOTOR_TYPE, 16U); }));
  CHECK(Refused(r, [&] { return r.drv.ReadRawParam(0x1000U, 0U); }));
  CHECK(Refused(r, [&] { return r.drv.ReadRawParam(0U, 16U); }));
  CHECK(Refused(r, [&] { return r.drv.SetParam(Param::OUTPUT_VOLTAGE_LIMIT, 100, 16U); }));
}

TEST_CASE("PowerDown takes the eight documented times and no more") {
  ParameterRig r;
  REQUIRE(r.Start());
  CHECK(Refused(r, [&] { return r.drv.PowerDown(ut::RawEnum<PowerDownTime>(8U)); }));
  CHECK(r.drv.PowerDown(ut::RawEnum<PowerDownTime>(7U)).ok());
}

TEST_CASE("A script is at most 255 instructions of script operations") {
  ParameterRig r;
  REQUIRE(r.Start());
  std::array<TmclInstruction, 256> script{};
  script.fill({.op = Tmcl::Mst, .type = 0U, .motor = 0U, .value = 0});
  const std::span<const TmclInstruction> all(script);
  CHECK_EQ(r.drv.ScriptDownload(all.first(255U)).error, Error::Ok);
  CHECK_EQ(r.state.chip.DownloadCount(), 255);
  CHECK(!r.state.chip.InDownload());
  CHECK(Refused(r, [&] { return r.drv.ScriptDownload(all); }));
  CHECK(Refused(r, [&] { return r.drv.ScriptDownload(all.first(0U)); }));
  script[0] = {.op = Tmcl::Mst, .type = 0x0FFFU, .motor = 15U, .value = 0};
  CHECK(r.drv.ScriptDownload(all.first(1U)).ok());
  script[0].type = 0x1000U;
  CHECK(Refused(r, [&] { return r.drv.ScriptDownload(all.first(1U)); }));
  script[0].type = 0U;
  script[0].motor = 16U;
  CHECK(Refused(r, [&] { return r.drv.ScriptDownload(all.first(1U)); }));
}

TEST_CASE("Script operations: motion, I/O and program flow; no download, boot or run control") {
  constexpr std::array<uint8_t, 11> kControl{3, 5, 6, 9, 10, 13, 14, 15, 19, 40, 57};
  constexpr std::array<uint8_t, 16> kOther{0,  2,   4,   7,   11,  12,  16,  18,
                                           58, 128, 132, 133, 136, 137, 157, 242};
  for (const uint8_t op : kControl) {
    CHECK(detail::IsScriptOp(ut::RawEnum<Tmcl>(op)));
  }
  for (const uint8_t op : kOther) {
    CHECK(!detail::IsScriptOp(ut::RawEnum<Tmcl>(op)));
  }
}

TEST_CASE("RAMDebug: Table 16 types only, and only the reads leave the chip unchanged") {
  ParameterRig r;
  REQUIRE(r.Start());
  CHECK(Refused(r, [&] { return r.drv.RamDebug(ut::RawEnum<RamDebugType>(2U), 0U, 0); }));
  CHECK(Refused(r, [&] { return r.drv.RamDebug(ut::RawEnum<RamDebugType>(15U), 0U, 0); }));
  CHECK(r.drv.RamDebug(RamDebugType::GetPretrigger, 0U, 0).ok()); // type 14, the last
  CHECK(Sent(r, 142, 14, 0, 0));
}
