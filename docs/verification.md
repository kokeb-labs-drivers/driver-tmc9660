# Verification

**Requirements traced to host tests; not verified on hardware; not certified.**

Each requirement of this component, and the host tests that verify it. This page shows the links
only. The results are in the `traceability` artifact of each CI run, read from that run.

This page is generated from `docs/requirements.yml` and the tags in the tests; do not edit it.

| Count | |
| --- | --- |
| Requirements | 18 |
| Approved by a person | 0 of 18 |
| Safety requirements | 18 |
| With at least one linked test | 18 |
| Verified on hardware | 0 of 18 (not run) |

The hardware column says how a requirement can be shown there: `bench` by a measurement, `target` by the
driver's calls on the microcontroller (no statement about the chip), `none` not at all.

A link is a claim that the test proves the requirement; a reviewer decides whether it does. The host
tests run against a model written from the datasheet, so a pass says nothing about a real chip.

## Matrix

| Requirement | Linked tests | Hardware |
| --- | --- | --- |
| [REQ-TMC9660-047](#req-tmc9660-047) | 5 | target: not run |
| [REQ-TMC9660-048](#req-tmc9660-048) | 6 | bench: not run |
| [REQ-TMC9660-049](#req-tmc9660-049) | 3 | bench: not run |
| [REQ-TMC9660-050](#req-tmc9660-050) | 4 | bench: not run |
| [REQ-TMC9660-051](#req-tmc9660-051) | 6 | target: not run |
| [REQ-TMC9660-052](#req-tmc9660-052) | 4 | target: not run |
| [REQ-TMC9660-053](#req-tmc9660-053) | 10 | none |
| [REQ-TMC9660-054](#req-tmc9660-054) | 16 | bench: not run |
| [REQ-TMC9660-055](#req-tmc9660-055) | 11 | none |
| [REQ-TMC9660-056](#req-tmc9660-056) | 6 | bench: not run |
| [REQ-TMC9660-057](#req-tmc9660-057) | 3 | bench: not run |
| [REQ-TMC9660-058](#req-tmc9660-058) | 17 | bench: not run |
| [REQ-TMC9660-059](#req-tmc9660-059) | 4 | target: not run |
| [REQ-TMC9660-060](#req-tmc9660-060) | 8 | bench: not run |
| [REQ-TMC9660-061](#req-tmc9660-061) | 5 | none |
| [REQ-TMC9660-062](#req-tmc9660-062) | 1 | none |
| [REQ-TMC9660-063](#req-tmc9660-063) | 9 | target: not run |
| [REQ-TMC9660-064](#req-tmc9660-064) | 7 | none |

## Start

### REQ-TMC9660-047

`EnsureInitialized()` checks the configuration first: an invalid one is `InvalidArgument` and nothing is sent. Until
a start has succeeded every call that needs the chip, except a stop, returns `NotInitialized` and sends nothing. No
such call starts or resets the chip.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader (device address); design decision
- **Safety requirement.** If it fails: An unchecked chip is commanded, or a frame goes to another device.
- **Code:** `src/tmc9660.ipp`

Tests:

- Config validation rejects every out-of-range field (`tests/test_errors.cpp`)
- Constructor does no I/O; every call returns NotInitialized before the start (`tests/test_parameter.cpp`)
- Deinitialize drops the pin and the driver refuses further calls (`tests/test_safety.cpp`)
- Start failures: bad Config sends nothing, wrong protocol, bus errors (`tests/test_parameter.cpp`)
- The constructor keeps the Config and calls nothing; a bad Config is never sent (`tests/test_requirements.cpp`)

### REQ-TMC9660-048

A start succeeds only when the chip gives its identity `0x544D0001` in the configured mode and, in parameter mode,
answers to exactly one frame layout (`Refused` otherwise). No parameter is written before that. A floating or
garbled line is `NoDevice`, another part is `DeviceIdMismatch`.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader, GetInfo; Parameter Mode Reference Manual rev 0, GetInfo and
  Communication; Register Mode Reference Manual rev 0, MCC_INFO_CHIP
- **Safety requirement.** If it fails: Another part, or nothing, is commanded, or a write lands on another
  parameter.
- **Code:** `src/tmc9660.ipp`

Tests:

- A chip of another type is DeviceIdMismatch at the end of the boot wait (`tests/test_start_edges.cpp`)
- A configured layout the chip does not answer refuses the start; nothing is written (`tests/test_layout.cpp`)
- A floating identity is NoDevice, another part's identity is DeviceIdMismatch (`tests/test_short_brake.cpp`)
- Auto refuses when both layouts are answered; an explicit one is then accepted (`tests/test_layout.cpp`)
- Identity mismatch in the bootloader (`tests/test_bootloader.cpp`)
- The probe sends reads only, and a bus failure in it is reported as such (`tests/test_layout.cpp`)

### REQ-TMC9660-049

A start never energises the motor: it raises no DRV_EN and sets no commutation mode or gate-driver enable. With
`Config::hardware_reset` DRV_EN is low before the chip is reset, or the start fails.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Clock and Control Description; design decision
- **Safety requirement.** If it fails: The motor moves or the bridge conducts at power-on.
- **Code:** `src/tmc9660.ipp`

Tests:

- A start energises nothing, in every mode, with and without a hardware reset (`tests/test_requirements.cpp`)
- Hardware reset at start-up, with DRV\_EN low first (`tests/test_parameter.cpp`)
- Hardware reset: a pin that cannot be driven or released fails the start (`tests/test_survivors.cpp`)

## Drive enable

### REQ-TMC9660-050

`EnableDrive()` energises only after both of the chip's fault words read zero, in the order fault check, DRV_EN,
commutation mode. A latched or unreadable fault is `DeviceFault`, and an undocumented mode is `InvalidArgument`.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, COMMUTATION_MODE, GENERAL_ERROR_FLAGS and GDRV_ERROR_FLAGS;
  19-101926 rev 1, DRV_EN
- **Safety requirement.** If it fails: A faulty power stage is switched on.
- **Code:** `src/tmc9660.ipp`

Tests:

- COMMUTATION\_MODE: only EnableDrive leaves System off; guards run before anything is energised
  (`tests/test_parameter.cpp`)
- EnableDrive accepts every commutation mode up to the highest (`tests/test_safety.cpp`)
- EnableDrive checks both fault words before it touches DRV\_EN (`tests/test_requirements.cpp`)
- Nothing is sent when an argument is invalid, on every bus (`tests/test_safety.cpp`)

### REQ-TMC9660-051

When `EnableDrive()` or `GateDriverStart()` fails after it began to switch the drive on, the drive is stopped before
the error is returned.

- **Status:** proposed, version 1
- **Source:** Design decision
- **Safety requirement.** If it fails: A failed call leaves the motor driven or a half-configured bridge enabled.
- **Code:** `src/tmc9660.ipp`

Tests:

- EnableDrive drops DRV\_EN again when any step fails (`tests/test_parameter.cpp`)
- EnableDrive: a DRV\_EN that cannot be raised is dropped again (`tests/test_restart_mode.cpp`)
- EnableDrive: a failure after the COMMUTATION\_MODE write stops the drive, no hook (`tests/test_stop_repeat.cpp`)
- EnableDrive: a failure after the COMMUTATION\_MODE write stops the drive, with hook (`tests/test_stop_repeat.cpp`)
- GateDriverStart: a pin that cannot be driven stops the start and switches off (`tests/test_gate_driver.cpp`)
- GateDriverStart: whichever transfer fails, the stage ends switched off (`tests/test_gate_driver.cpp`)

### REQ-TMC9660-052

Of the driver's own writes only `EnableDrive()` and `GateDriverStart()` energise. `SetParam()`, `ScriptDownload()`,
`WriteReg()` and `UpdateReg()` refuse a value that would, and send nothing. A script already stored on the chip is
not covered (Safety page).

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, COMMUTATION_MODE; Register Mode Reference Manual rev 0,
  MCC_GDRV_HW and MCC_PWM_CONFIG; design decision
- **Safety requirement.** If it fails: The motor is energised by a call that checks no fault.
- **Code:** `src/tmc9660.ipp`

Tests:

- COMMUTATION\_MODE: only EnableDrive leaves System off; guards run before anything is energised
  (`tests/test_parameter.cpp`)
- ScriptDownload refuses SAP and AAP of COMMUTATION\_MODE and sends nothing (`tests/test_hardening.cpp`)
- ScriptDownload still allows a stop and other parameters (`tests/test_hardening.cpp`)
- Writes that energise the gate driver are refused outside GateDriverStart (`tests/test_register.cpp`)

### REQ-TMC9660-053

`GateDriverStart()` returns `Ok` only with fault reporting and protection enabled, read back, and no fault latched.
A configuration that does not fit the registers is refused, and a fault latched before the start is kept, not
cleared.

- **Status:** proposed, version 1
- **Source:** Register Mode Reference Manual rev 0, MCC_GDRV registers and Protection Setup
- **Safety requirement.** If it fails: The stage runs without its overcurrent and short protection, or a start hides
  a fault.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a latched gate-driver fault or a shorted bridge cannot be made safely; needs a
  fault-injection fixture

Tests:

- GateDriverStart ignores the bootstrap flags and starts after the evidence is cleared
  (`tests/test_gate_driver.cpp`)
- GateDriverStart refuses a condition that latches again after the clear (`tests/test_gate_driver.cpp`)
- GateDriverStart refuses a latched status bit and leaves the evidence in place (`tests/test_gate_driver.cpp`)
- GateDriverStart: MCC\_GDRV\_FAULT bits 3:0, 19:16, 29 and 31 refuse, the others do not
  (`tests/test_gate_driver.cpp`)
- GateDriverStart: STATUS\_EN and PROT\_EN are written after the bootstrap settle time
  (`tests/test_gate_driver.cpp`)
- GateDriverStart: a protection word the chip does not keep is VerifyFailed and switches off
  (`tests/test_gate_driver.cpp`)
- GateDriverStart: a trip right after the protections are on is DeviceFault and off (`tests/test_gate_driver.cpp`)
- GateDriverStart: every MCC\_GDRV\_STATUS bit but the bootstrap flags refuses the start
  (`tests/test_gate_driver.cpp`)
- GateDriverStart: invalid configuration sends nothing, a bus failure never leaves the outputs on
  (`tests/test_register.cpp`)
- GateDriverStart: the protection words must fit their registers (`tests/test_gate_driver.cpp`)

## Stop

### REQ-TMC9660-054

A stop is never refused. `DisableDrive()` and `Deinitialize()` drive DRV_EN low and send the stop in every state,
also before a start, after a reset and after an application start whose reply was lost. `MotorStop()` waits for no
check.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, DRV_EN and START_MOTOR_CTRL; Parameter Mode Reference Manual rev 0, MST; design
  decision
- **Safety requirement.** If it fails: The motor cannot be stopped.
- **Code:** `src/tmc9660.ipp`

Tests:

- A start whose reply is late on UART: the driver follows it, no silent stop (`tests/test_start_follow.cpp`)
- A start whose transfer fails on SPI or UART: the driver follows it, no silent stop (`tests/test_start_follow.cpp`)
- BlStartApplication: an application that does not identify itself is not adopted (`tests/test_hardening.cpp`)
- Boot-mode word written with START already set: a start, under either reading (A24) (`tests/test_start_follow.cpp`)
- Deinitialize after UnexpectedReset drops DRV\_EN and stops, SPI parameter mode (`tests/test_stop_paths.cpp`)
- Deinitialize after UnexpectedReset drops DRV\_EN and stops, UART parameter mode (`tests/test_stop_paths.cpp`)
- Deinitialize after UnexpectedReset drops DRV\_EN and zeroes the enables, register SPI
  (`tests/test_stop_paths.cpp`)
- Deinitialize before any start still drops the pin (`tests/test_stop_paths.cpp`)
- Deinitialize drops the pin and the driver refuses further calls (`tests/test_safety.cpp`)
- DisableDrive in every mode and under every single bus failure always drops the pin (`tests/test_safety.cpp`)
- DisableDrive is never refused (`tests/test_parameter.cpp`)
- DisableDrive on SPI with an unseen reset: the stop is sent and confirmed (`tests/test_stop_paths.cpp`)
- MotorStop is never gated by a probe or a mode flag (`tests/test_safety.cpp`)
- MotorStop on SPI with an unseen reset and a chip that ignores the first command (`tests/test_stop_paths.cpp`)
- SPI: the stops send their command first, never a probe in front of it (`tests/test_restart_mode.cpp`)
- UART: MotorStop after a late reply is confirmed by its repeat (`tests/test_stop_repeat.cpp`)

### REQ-TMC9660-055

A stop that may not have taken effect is never `Ok`. A lost stop is sent once more, and a register-mode stop is read
back. Without a DRV_EN hook, a chip that may still drive the PWM, or that cannot be addressed, is an error.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, System Off and IDLE_MOTOR_PWM_BEHAVIOR; design decision
- **Safety requirement.** If it fails: The caller believes the motor is stopped while it is driven.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** needs a board without a DRV_EN connection and a lost frame at a chosen step

Tests:

- No DRV\_EN hook and no proved protocol: DisableDrive() is not a silent Ok (`tests/test_restart_mode.cpp`)
- No DRV\_EN hook, bootloader adopted: the stop checks the bootloader still runs (`tests/test_start_follow.cpp`)
- No DRV\_EN hook: a chip that keeps IDLE\_MOTOR\_PWM\_BEHAVIOR at 0 fails the stop (`tests/test_idle_pwm.cpp`)
- No DRV\_EN hook: a stop is never Ok while the PWM may still be driven, SPI and UART (`tests/test_idle_pwm.cpp`)
- No DRV\_EN hook: a stop whose frame is lost is sent again, SPI and UART (`tests/test_stop_repeat.cpp`)
- No DRV\_EN hook: the stop switches the PWM off though IDLE\_MOTOR\_PWM\_BEHAVIOR was 0 (`tests/test_idle_pwm.cpp`)
- No hook, bootloader adopted, unseen restart into an application: stop, then recover (`tests/test_start_edges.cpp`)
- Register-mode stop: a failed read-back is reported, whichever word (`tests/test_restart_mode.cpp`)
- Register-mode stop: two lost writes in a row are an error, the next enable is cleared (`tests/test_idle_pwm.cpp`)
- The stop forces IDLE\_MOTOR\_PWM\_BEHAVIOR to 1 even when the Config allows 0 (`tests/test_idle_pwm.cpp`)
- With a DRV\_EN hook a lost stop frame is sent again too (`tests/test_stop_repeat.cpp`)

### REQ-TMC9660-056

`ShortBrake()` brakes only when DRV_EN is already high and the gate driver has no fault; otherwise it coasts with
the full stop. It never raises DRV_EN, and it returns which of the two it did.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, COMMUTATION_MODE; design decision
- **Safety requirement.** If it fails: The caller is told the motor is braked while it coasts, or a stop enables the
  bridge.
- **Code:** `src/tmc9660.ipp`

Tests:

- After a restart with a hardware reset, DRV\_EN is known low: ShortBrake coasts (`tests/test_short_brake.cpp`)
- ShortBrake outside parameter mode coasts: a stop is never refused (`tests/test_short_brake.cpp`)
- ShortBrake with DRV\_EN high brakes and leaves the pin alone (`tests/test_short_brake.cpp`)
- ShortBrake with DRV\_EN low never raises it and reports coast (`tests/test_short_brake.cpp`)
- ShortBrake with a latched gate-driver flag coasts: mode 0, DRV\_EN low (`tests/test_short_brake.cpp`)
- ShortBrake: a lost write is followed by the full stop; other modes send nothing (`tests/test_short_brake.cpp`)

### REQ-TMC9660-057

`IsDriveOff()` answers from what the chip reads back, not from what the driver last sent.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, COMMUTATION_MODE; Register Mode Reference Manual rev 0,
  MCC_GDRV_HW and MCC_PWM_CONFIG; design decision
- **Safety requirement.** If it fails: A running drive is reported off.
- **Code:** `src/tmc9660.ipp`

Tests:

- IsDriveOff in parameter mode reads COMMUTATION\_MODE (`tests/test_short_brake.cpp`)
- IsDriveOff in register mode proves both energising registers clear (`tests/test_short_brake.cpp`)
- IsDriveOff needs an initialised driver in both modes (`tests/test_short_brake.cpp`)

## Faults and resets

### REQ-TMC9660-058

A chip reset that the bus, the canary variable, the watchdog flag or FAULTN shows is returned as `UnexpectedReset`.
The driver is then uninitialised and writes nothing more until the next start. The Safety page lists what each bus
can show.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, SPI status and GENERAL_ERROR_FLAGS; Register Mode Reference
  Manual rev 0, SPI reply; 19-101926 rev 1, Bootloader status and FAULTN; design decision (A7, A18)
- **Safety requirement.** If it fails: A write reaches a chip that lost its configuration, or a restart goes
  unnoticed.
- **Code:** `src/tmc9660.ipp`

Tests:

- A WATCHDOG\_EVENT that was already set at the start is not a new reset (`tests/test_hardening.cpp`)
- A chip restart between the command and its reply request is seen (`tests/test_safety.cpp`)
- Bootloader SPI: a command with an effect is not sent first after an unseen reset (`tests/test_survivors.cpp`)
- Bootloader SPI: a read after an unseen reset is UnexpectedReset, not data (`tests/test_stop_repeat.cpp`)
- Bootloader SPI: a write after an unseen reset is not executed (`tests/test_hardening.cpp`)
- Parameter mode over SPI: after an unseen reset no call writes (`tests/test_safety.cpp`)
- Parameter mode over UART: the canary stops every write after an unseen reset (`tests/test_safety.cpp`)
- Register SPI: a jump of the datagram counter is seen on every datagram of a call (`tests/test_hardening.cpp`)
- Register SPI: a lost datagram or a stray boot bit is a reset (`tests/test_register.cpp`)
- Register SPI: a reset between the baseline datagram and the next one is seen (`tests/test_survivors.cpp`)
- Register UART writes consult FAULTN when asked to; the stop does not (`tests/test_hardening.cpp`)
- Register mode over SPI: after an unseen reset no write follows (`tests/test_safety.cpp`)
- Service sees a watchdog reset through WATCHDOG\_EVENT when the canary is off (`tests/test_hardening.cpp`)
- Service: FAULTN and the heartbeat read (`tests/test_parameter.cpp`)
- UART canary: a failed canary read is its own error, not a reset (`tests/test_hardening.cpp`)
- Unseen reset over SPI: no write follows, the driver becomes uninitialised (`tests/test_parameter.cpp`)
- Unseen reset over UART: the canary stops the write (`tests/test_parameter.cpp`)

## Limits and commissioning

### REQ-TMC9660-059

`SetParam()` sends nothing for a value the parameter table does not allow (`InvalidArgument`), or one that would
keep the PWM on after a stop (`Refused`, unless `Config::allow_pwm_in_system_off` is set).

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, parameter tables and IDLE_MOTOR_PWM_BEHAVIOR; design decision
- **Safety requirement.** If it fails: A current, voltage or speed limit is set to a wrong value, or a later stop
  leaves the PWM on.
- **Code:** `src/tmc9660.ipp`

Tests:

- Every parameter of Table 57 is reachable and validated (`tests/test_parameter.cpp`)
- Nothing is sent when an argument is invalid, on every bus (`tests/test_safety.cpp`)
- SetParam and GetParam: round trip, signs, validation sends nothing (`tests/test_parameter.cpp`)
- SetParam(IDLE\_MOTOR\_PWM\_BEHAVIOR, 0) is Refused unless the Config allows it (`tests/test_idle_pwm.cpp`)

### REQ-TMC9660-060

The chip is not reconfigured, rebooted or put to sleep with the drive on. A change of motor type and a factory reset
are refused; `ReturnToBootloader()` and `PowerDown()` stop the drive first and go no further when that fails.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, MOTOR_TYPE, FactoryDefault and power down; 19-101926 rev 1,
  erratum 3; design decision
- **Safety requirement.** If it fails: The chip changes its motor model or restarts while the bridge is driven.
- **Code:** `src/tmc9660.ipp`

Tests:

- Boot is not sent when the chip acknowledges the stop but stays on (erratum 3) (`tests/test_safety.cpp`)
- Boot with the system on never reaches the chip (`tests/test_safety.cpp`)
- COMMUTATION\_MODE: only EnableDrive leaves System off; guards run before anything is energised
  (`tests/test_parameter.cpp`)
- PowerDown does not go on after a stop that failed (`tests/test_survivors.cpp`)
- PowerDown switches off first and leaves the driver uninitialised (`tests/test_parameter.cpp`)
- RamDebug, I/O, reference search, stored settings (`tests/test_parameter.cpp`)
- ReturnToBootloader: a stop whose pin write fails sends no Boot (`tests/test_restart_mode.cpp`)
- ReturnToBootloader: system off first, then Boot, then the bootloader answers (`tests/test_parameter.cpp`)

### REQ-TMC9660-061

No application is started with a reserved boot mode or a clock other than 40 MHz. `BlWriteConfig()` writes the boot
mode last, once every other word read back as written and, for a start, the PLL is locked. It changes a supply
voltage only with `allow_ldo_change`.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader, Configuration; design decision
- **Safety requirement.** If it fails: An application starts with wrong timing or half a configuration, or a supply
  voltage damages the board.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the rig does not write the boot configuration, and a wrong LDO voltage can damage it

Tests:

- BlWriteConfig does not start the application while the PLL reads as unlocked (`tests/test_bootloader.cpp`)
- BlWriteConfig refuses an unsafe start and writes nothing (`tests/test_bootloader.cpp`)
- BlWriteConfig: LDO changes need allow\_ldo\_change (`tests/test_bootloader.cpp`)
- BlWriteConfig: a read-back mismatch stops before the boot-mode word (`tests/test_bootloader.cpp`)
- BlWriteConfig: the PLL must lock after a clock change (`tests/test_bootloader.cpp`)

### REQ-TMC9660-062

The driver never writes the one-time-programmable memory: `BlWrite32()` refuses it and the configuration bank, and
there is no call that burns it.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, OTP and Errata; design decision
- **Safety requirement.** If it fails: The part is permanently misconfigured.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the refused write never reaches the chip

Tests:

- OTP and the configuration bank are never written through BlWrite32 (`tests/test_bootloader.cpp`)

## Communication errors

### REQ-TMC9660-063

A call that fails returns an error and no value: a failed transfer is `Bus` or `Timeout`, a corrupted or foreign
reply is `Crc` or `BadReply`, and an error status of the chip is `Nack`, kept for `GetLastReply()`.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, UART framing; Parameter Mode Reference Manual rev 0, reply format and TMCL status
  codes
- **Safety requirement.** If it fails: A zero, stale, corrupted or foreign value is taken as measured.
- **Code:** `src/tmc9660.ipp`

Tests:

- A UART reply from another host or another address is rejected (`tests/test_hardening.cpp`)
- A failed transfer is Bus and the call returns no value (`tests/test_requirements.cpp`)
- A reply that echoes another command is BadReply, on SPI and UART (`tests/test_hardening.cpp`)
- Bootloader UART: CRC error, timeout, bus fault, wrong address (`tests/test_bootloader.cpp`)
- Nack: the chip's error status is reported and kept (`tests/test_parameter.cpp`)
- Register SPI: a failed request status is Nack (`tests/test_hardening.cpp`)
- Register-mode bus failures are reported and keep the driver usable (`tests/test_register.cpp`)
- Result carries a value only on success (`tests/test_errors.cpp`)
- UART replies: timeout, fault, bad checksum, wrong address (`tests/test_parameter.cpp`)

### REQ-TMC9660-064

A retry asks again for the reply and never repeats a command, except a stop, and ends in `Busy`. A late UART reply
is drained before the next request, so it never answers another one.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, SPI status; 19-101926 rev 1, Bootloader status; design decision
- **Safety requirement.** If it fails: A command with an effect runs twice, or an old value answers a new request.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a busy chip and a late reply cannot be provoked on the rig

Tests:

- A corrupted reply also resynchronises before the next request (`tests/test_resync.cpp`)
- A drain that fails leaves the line dirty: no stale reply answers a later read (`tests/test_resync.cpp`)
- A late reply does not shift the next read, with a port that does not flush (`tests/test_resync.cpp`)
- Bootloader SPI: BUSY never repeats the command, the model counts executions (`tests/test_survivors.cpp`)
- SPI replies: NOT\_READY and CHECKSUM\_ERROR repeat only the reply request (`tests/test_parameter.cpp`)
- The reply request is repeated spi\_reply\_retries times and no more (`tests/test_safety.cpp`)
- UART: DisableDrive after a failed exchange sends the stop first, parameter mode (`tests/test_idle_pwm.cpp`)
