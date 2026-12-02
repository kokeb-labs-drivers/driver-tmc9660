// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The driver-tmc9660 authors
/**
 * @file port_without_delay.cpp
 * @brief Must NOT compile: the chip's boot and reply waits need the port's DelayUs(); it is a
 * requirement, never skipped.
 *
 * EXPECT: DelayUs
 */
#include <cstddef>
#include <cstdint>

#include "tmc9660.hpp"

class P : public tmc9660::SpiInterface<P> {
public:
  bool EnsureInitialized() noexcept {
    return true;
  }
  bool Transfer(const uint8_t* tx, uint8_t* rx, std::size_t len) noexcept {
    static_cast<void>(tx);
    static_cast<void>(rx);
    return len > 0U;
  }
};

int main() {
  P port;
  tmc9660::TMC9660<P> chip(port);
  return static_cast<int>(chip.EnsureInitialized().error);
}
