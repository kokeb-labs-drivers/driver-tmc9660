# Changelog

All notable changes to this repository are listed here. Versions follow [Semantic Versioning](https://semver.org/).
Entries under **Breaking** need source changes in code that used the affected API; any of them calls for a major
version bump (a minor bump before 1.0).

## [Unreleased]

### Breaking

- A `GpioSet()`, `GpioGet()` or `Log()` hook with the wrong parameters is a compile error. It was taken for a
  missing hook and never called. A port with such a member under a hook's name must correct its signature or rename
  it.

### Added

- Requirements of the safety-relevant behaviour in `docs/requirements.yml` (all proposed), traced to host tests
  (`docs/verification.md`), and a bench test for a real chip (`examples/esp32`, not yet run).
- The 46 requirements of 0.1.0-rc.5 are merged into 18, one per promise a user relies on: REQ-TMC9660-001 to 046 are no
  longer used. No behaviour or test changed.

### Fixed

- `ShortBrake()` after a restart with `Config::hardware_reset` reported `ShortBrake` while the motor coasted: the reset
  pulse drove DRV_EN low without the driver recording it. It now returns `Coast`.
- `ScriptDownload()` over UART with `Config::uart_canary` on (the default) failed with `Nack`: the canary read before
  each instruction was stored in the script and answered "loaded". The canary is now read once, after the download.

### Changed

- The ESP32 examples build with espidf-tools v1.1.0, which takes ESP-IDF v5.5.7 (Mbed TLS 3.6.8 security fixes) instead
  of the moving `release/v5.5`; the CI container has the same commit.
- **plan-driver skill: the driver stands on its own.** The plan no longer surveys kb-core or proposes
  concepts to it; section 5 lists what the driver asks of its own port and board instead.

## [0.1.0] - 2026-12-10

### Added

- `ShortBrake()`: a stop with the low-side FETs on (`COMMUTATION_MODE` 1) that never asserts DRV_EN and is not refused
  by a latched `GENERAL_ERROR_FLAGS` bit; with DRV_EN low or not raised by the driver, or a latched gate-driver flag,
  it coasts (`DisableDrive()`) and reports `StopMode::Coast`. `IsDriveOff()` reads the stop back in parameter mode
  (`COMMUTATION_MODE`) and register mode (`MCC_GDRV_HW`, `MCC_PWM_CONFIG`);
  `DisableDrive()` uses the same read. `ShortBrake()` is never refused: register mode, an uninitialised driver or a
  seen reset coast.
- `Error::NoDevice` (22): an identity of all zeros or all ones, or a boot wait whose every poll failed its checksum,
  is "nothing answers", not `DeviceIdMismatch` (a valid identity of another part).
- TMC9660 driver, first version: the bootloader (information, memory, typed configuration, guarded application start,
  flash erase), parameter mode (289 checked parameters, global parameters, scripts, RAMDebug, I/O) and register mode
  (163 checked registers, fields, RAMDebug, guarded gate-driver start), over SPI or UART.
- Safety guards: the drive is enabled only through `EnableDrive()` and `GateDriverStart()` after the error flags are
  read, `DisableDrive()` is never refused, no write follows a reset the driver saw, and the OTP is never written.
- Documented ambiguities (A1 to A24), most with a configuration knob (`Config`, `Quirks`).
- `Quirks::tmcl_layout` (`Auto`, `MotorHigh`, `TypeHigh`): the TMCL byte layout is probed with two reads at start-up
  and the start is refused when it is not decided; `Config::uart_resync_us`: the gap after a failed UART exchange
  before the line is drained.
- `GateDriverStart()` writes `GDRV_PROT`, `GDRV_OCP_UVW`, `GDRV_OCP_Y2`, `GDRV_STATUS_EN` and `GDRV_PROT_EN`
  (`GateDriverRegConfig::gdrv_prot`, `gdrv_ocp_uvw`, `gdrv_ocp_y2`, `status_en`, `prot_en`) and reads the latched
  status before clearing it.
- `Config::allow_pwm_in_system_off`: `SetParam(IDLE_MOTOR_PWM_BEHAVIOR, 0)` is `Refused` without it, and the stop of a
  port with no DRV_EN hook sets the parameter to 1 (PM "System Off") and fails rather than return `Ok` with the PWM
  active. A stop is sent before a UART line is resynchronised, a failed register-mode stop write is repeated once, and
  `GateDriverStart()` reads the latched evidence again after the protections are on (`DeviceFault` on a trip).
- `PowerDown()` and `ReturnToBootloader()` return `UnexpectedReset` and send nothing after their stop when the stop
  saw a reset (found by the fuzz gate: `PowerDown()` returned `NotInitialized` after sending, `ReturnToBootloader()`
  sent `Boot`). A UART drain that fails leaves the line dirty and the call returns `Bus` without sending (a stale reply
  could answer the next read). The fuzz target's reset promise now follows the driver's current mode.
- The parameter-mode stop and `MotorStop()` are sent once more after any failure, not only after a reported reset
  (the repeat resynchronises a dirty UART line first); a failed `EnableDrive()` runs the full stop of
  `DisableDrive()`, so it leaves the drive stopped also without a DRV_EN hook.
- A failed `EnsureInitialized()` keeps the protocol the driver last proved, so a stop after a failed restart still
  reaches a started application; without a proved protocol in bootloader mode and without a DRV_EN hook,
  `DisableDrive()` returns `NotInitialized` instead of `Ok`. `Config::uart_resync_us` is now 150 ms (50 % over the
  chip's discard gap, A6).
- A start of the application from the bootloader whose write fails other than by a bootloader error status, or any
  write of the boot-mode word with `START_MOTOR_CTRL` set (A24), is followed as a start, so a later stop reaches the
  application. With the bootloader adopted and no DRV_EN hook, `DisableDrive()` is `Ok` only when the bootloader still
  answers.
- The identity wait after a reset, a start or `Boot` is bounded by `boot_timeout_ms`: each failed UART poll is charged
  its reply wait, resync gap and drains. In bootloader mode without a DRV_EN hook, a stop that finds no bootloader
  sends the stop of the application the last BOOT_MODE read named (or `Config::mode`) and leaves the driver
  uninitialised in that protocol.
- `docs/deviations.yml`: the repository's (empty) deviation record file, read by the MISRA workflow.
- `BlEraseFlashSector(address, allow_partition_table)` checks alignment and range and refuses sector 0 unless asked.
- `Service()` sees a `WATCHDOG_EVENT` as a restart in parameter mode.
- `tools/gen_tables/extract_check.py`: re-derives the table counts from the manuals' text.
- The generator of the parameter and register tables (`tools/gen_tables`), the model-based tests, a fuzz target and
  the mutation tool (`tools/mutants`).
- Documentation: hardware figures and tables, bootloader, parameter mode, register mode, safety, ambiguities, coverage
  of the chip's features.
- Declares its hardware level in `driver.yml` (`hardware.level: H0`, host model only) and in the README badge; nothing
  in this driver is verified on a chip.

### Changed

- `EnsureInitialized()` returns `NoDevice` instead of `DeviceIdMismatch` when the identity reads all zeros or all ones
  over SPI, and when every poll of the boot wait was garbled (checksum failures, floating identity). A valid UART
  reply with another identity, including 0 or all ones, stays `DeviceIdMismatch`.
- Takes driver-template #45: `tools/preflight.sh --container` also runs the ESP32 example builds and the MISRA scan, and
  the host tests accept the GCC 10 floor.
- Builds and passes its tests with the declared compiler floor, GCC 10 and Clang 13 (`language.compilers`), as the
  weekly floor job checks.

### Fixed

- docs/datasheets.yml states the document number, revision and date that the document prints, and says `none printed`
  where it prints none.
