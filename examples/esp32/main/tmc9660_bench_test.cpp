// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file tmc9660_bench_test.cpp
 * @brief The bench test of docs/bench-rig.md on an ESP32: the steps are in bench_test.hpp, this
 * file is the board (the port, the DRV_EN sense pin and the operator at the console).
 */
#include <cstdio>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "bench_test.hpp"
#include "esp32_tmc9660_port.hpp"

#ifndef BENCH_COMMIT
#define BENCH_COMMIT "unknown"
#endif

namespace {

/// The input that reads DRV_EN back (a wire from GPIO4 to it).
constexpr gpio_num_t kSensePin = GPIO_NUM_3;

struct Esp32Board {
  using Port = Esp32Tmc9660Port;
  Port port;

  Port& Hw() noexcept {
    return port;
  }
  bool SenseDrvEn(bool& high) noexcept {
    high = gpio_get_level(kSensePin) != 0;
    return true;
  }
  void Print(const char* line) noexcept {
    std::printf("%s\n", line);
    std::fflush(stdout);
  }
  bool Ask(BenchStep step) noexcept {
    static constexpr const char* kTexts[] = {
        "take the SDO wire off", "put the SDO wire back", "connect FAULTN to GND",
        "remove the FAULTN connection",
        "power the chip off and on again (leave the ESP32 running)"};
    std::printf(">> %s, then press Enter (or s and Enter to skip)\n",
                kTexts[static_cast<int>(step)]);
    std::fflush(stdout);
    char first = '\0';
    while (true) {
      const int c = std::getchar();
      if (c == EOF) {
        vTaskDelay(pdMS_TO_TICKS(50));
      } else if ((c == '\n') || (c == '\r')) {
        return (first != 's') && (first != 'S');
      } else if (first == '\0') {
        first = static_cast<char>(c);
      } else {
        // The rest of the line.
      }
    }
  }
};

} // namespace

extern "C" void app_main(void) {
  static Esp32Board board;
  gpio_config_t io{};
  io.pin_bit_mask = 1ULL << static_cast<unsigned>(kSensePin);
  io.mode = GPIO_MODE_INPUT;
  io.pull_down_en = GPIO_PULLDOWN_ENABLE;
  static_cast<void>(gpio_config(&io));
  static BenchTest<Esp32Board> test(board);
  static_cast<void>(test.Run(BENCH_COMMIT));
}
