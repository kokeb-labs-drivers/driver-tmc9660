// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_bootfields.cpp
 * @brief Where every `BootField` lives in the 64-byte configuration memory, as the field's own
 * documentation states it (byte offset and bits), and the limits of a partition table.
 */
#include "fixture.hpp"

using namespace tmc9660;

namespace {

struct Place {
  BootField field;
  uint8_t offset; ///< Byte offset in the configuration memory.
  uint8_t low;    ///< First bit, counted from that byte.
  uint8_t width;
};

using F = BootField;
constexpr std::array<Place, 76> kPlaces{{
    {F::LdoVext1, 0, 0, 2},
    {F::LdoVext2, 0, 2, 2},
    {F::LdoSsVext1, 0, 4, 2},
    {F::LdoSsVext2, 0, 6, 2},
    {F::LdoShortFault, 0, 8, 1},
    {F::DeviceAddress, 2, 0, 8},
    {F::HostAddress, 2, 8, 8},
    {F::UartTxenPostDelay, 4, 0, 8},
    {F::UartTxenPreDelay, 4, 8, 8},
    {F::BlDisableUart, 6, 0, 1},
    {F::BlDisableSpi, 6, 1, 1},
    {F::BlSpiSelect, 6, 2, 1},
    {F::BlUartRx, 6, 3, 1},
    {F::BlUartTx, 6, 4, 1},
    {F::BlUartTxen, 6, 5, 2},
    {F::BlUartBaudrate, 6, 7, 3},
    {F::BlSpi0Sck, 6, 10, 1},
    {F::BootMode, 8, 0, 2},
    {F::BlReadyFault, 8, 2, 1},
    {F::BlExitFault, 8, 3, 1},
    {F::DisableSelftest, 8, 8, 1},
    {F::BlConfigFault, 8, 9, 1},
    {F::StartMotorCtrl, 8, 12, 1},
    {F::SpiFlashEn, 10, 0, 1},
    {F::SpiFlashCs, 10, 3, 5},
    {F::SpiFlashFreq, 10, 8, 4},
    {F::I2cEepromEn, 12, 0, 1},
    {F::I2cEepromSda, 12, 1, 2},
    {F::I2cEepromScl, 12, 3, 2},
    {F::I2cEepromAddr, 12, 5, 3},
    {F::I2cEepromFreq, 12, 8, 3},
    {F::GpioOut, 14, 0, 16},
    {F::GpioOutEn, 16, 0, 16},
    {F::GpioPullUp, 18, 0, 16},
    {F::GpioPullDown, 20, 0, 16},
    {F::Gpio16To18Out, 22, 0, 3},
    {F::Gpio16To18OutEn, 22, 3, 3},
    {F::Gpio16To18PullDown, 22, 6, 3},
    {F::Gpio16To18PullUp, 22, 9, 3},
    {F::GpioAnalog2To5, 22, 12, 4},
    {F::ClockReserved1, 24, 0, 7},
    {F::ClockExtNotInt, 24, 8, 1},
    {F::ClockXtalCfg, 24, 9, 3},
    {F::ClockXtalBoost, 24, 12, 1},
    {F::ClockExtNotXtal, 24, 13, 1},
    {F::ClockPllOutSel, 24, 16, 2},
    {F::ClockRdiv, 24, 18, 5},
    {F::ClockSysClkDiv, 24, 23, 2},
    {F::HallEnable, 32, 0, 1},
    {F::HallU, 32, 4, 2},
    {F::HallV, 32, 6, 2},
    {F::HallW, 32, 8, 2},
    {F::Abn1Enable, 32, 1, 1},
    {F::Abn1A, 32, 10, 2},
    {F::Abn1B, 32, 12, 2},
    {F::Abn1N, 32, 14, 2},
    {F::RefL, 34, 0, 2},
    {F::RefR, 34, 2, 2},
    {F::RefH, 34, 4, 3},
    {F::StepDirEnable, 34, 8, 1},
    {F::StepPin, 34, 9, 2},
    {F::DirPin, 34, 11, 1},
    {F::Abn2Enable, 34, 12, 1},
    {F::Abn2A, 34, 13, 1},
    {F::Abn2B, 34, 14, 2},
    {F::BrakeChopperEnable, 36, 4, 1},
    {F::BrakeChopperOutput, 36, 5, 5},
    {F::MechBrakeEnable, 36, 12, 1},
    {F::MechBrakeOutput, 36, 13, 2},
    {F::SpiEncEnable, 38, 0, 1},
    {F::SpiEncBlock, 38, 1, 1},
    {F::SpiEncMode, 38, 2, 2},
    {F::SpiEncFreq, 38, 4, 4},
    {F::SpiEncCsPin, 38, 8, 2},
    {F::MemTmclScript, 40, 0, 2},
    {F::MemParameters, 40, 2, 2},
}};

bool OnlyWordIs(const BootConfig& c, std::size_t index, uint32_t value) {
  bool ok = true;
  for (std::size_t i = 0U; i < BootConfig::kWords; ++i) {
    ok = ok && (c.Word(i) == ((i == index) ? value : 0U));
  }
  return ok;
}

PartitionEntry Entry(uint8_t type, uint32_t offset, uint32_t size) {
  PartitionEntry e;
  e.type = type;
  e.offset = offset;
  e.size = size;
  return e;
}

bool TableAccepted(std::initializer_list<PartitionEntry> entries, uint8_t size_index,
                   uint8_t sector_index) {
  std::array<uint8_t, 128> out{};
  return BuildPartitionTable(std::span<const PartitionEntry>(entries.begin(), entries.size()),
                             size_index, sector_index, out)
      .ok();
}

} // namespace

TEST_CASE("Every boot field sits at its documented byte and bits, and nowhere else") {
  CHECK_EQ(kPlaces.size(), static_cast<std::size_t>(F::MemParameters) + 1U);
  for (const Place& p : kPlaces) {
    const uint32_t max = (1U << p.width) - 1U;
    const std::size_t word = p.offset / 4U;
    const uint32_t shift = ((p.offset % 4U) * 8U) + p.low;
    CHECK_EQ(BootConfig::MaxOf(p.field), max);
    BootConfig c;
    CHECK_EQ(c.Set(p.field, max), Error::Ok);
    CHECK(OnlyWordIs(c, word, max << shift));
    CHECK_EQ(c.Get(p.field), max);
    CHECK_EQ(c.Set(p.field, max + 1U), Error::InvalidArgument);
    CHECK(OnlyWordIs(c, word, max << shift));
  }
}

TEST_CASE("A value that is not a boot field reads 0 and has no range") {
  const auto none = ut::RawEnum<BootField>(76U);
  BootConfig c;
  CHECK_EQ(c.Set(BootField::LdoVext1, 3U), Error::Ok);
  CHECK_EQ(c.Get(none), 0U);
  CHECK_EQ(BootConfig::MaxOf(none), 0U);
  CHECK_EQ(c.Set(none, 0U), Error::InvalidArgument);
}

TEST_CASE("Partitions may touch but not overlap; a parameter partition needs 0x400 bytes") {
  // Sector index 10: 1 KiB sectors.
  CHECK(TableAccepted({Entry(2, 0x400, 0x400), Entry(4, 0x800, 0x400)}, 19, 10));
  CHECK(TableAccepted({Entry(4, 0x800, 0x400), Entry(2, 0x400, 0x400)}, 19, 10));
  CHECK(!TableAccepted({Entry(2, 0x400, 0x800), Entry(4, 0x800, 0x400)}, 19, 10));
  CHECK(!TableAccepted({Entry(4, 0x800, 0x400), Entry(2, 0x400, 0x800)}, 19, 10));
  // Sector index 0 means "unknown": any byte alignment, but the size rules stay.
  CHECK(TableAccepted({Entry(4, 1, 1)}, 0, 0));
  CHECK(TableAccepted({Entry(2, 3, 0x400)}, 31, 0));
  CHECK(!TableAccepted({Entry(2, 3, 0x3FF)}, 31, 0));
  CHECK(!TableAccepted({Entry(4, 0, 0)}, 0, 0));
  CHECK(TableAccepted({Entry(4, 0, 0x8000'0000U)}, 31, 31));
  CHECK(!TableAccepted({Entry(4, 0, 0x8000'0000U)}, 32, 31));
  CHECK(!TableAccepted({Entry(4, 0, 0x8000'0000U)}, 31, 32));
}

TEST_CASE("A partition table needs exactly 16 + 24 bytes per entry") {
  const std::array<PartitionEntry, 2> two{Entry(4, 0, 1), Entry(4, 1, 1)};
  std::array<uint8_t, 64> exact{};
  std::array<uint8_t, 63> small{};
  CHECK(BuildPartitionTable(two, 0, 0, exact).ok());
  CHECK(!BuildPartitionTable(two, 0, 0, small).ok());
  CHECK_EQ(exact[40 + 16], 1U); // the second entry's offset, 24 bytes after the first's
}
