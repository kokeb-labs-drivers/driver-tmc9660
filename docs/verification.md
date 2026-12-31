# Verification

**Requirements traced to host tests; not verified on hardware; not certified.**

Each requirement of this component, and the host tests that verify it. This page shows the links
only. The results are in the `traceability` artifact of each CI run, read from that run.

This page is generated from `docs/requirements.yml` and the tags in the tests; do not edit it.

| Count | |
| --- | --- |
| Requirements | 46 |
| Approved by a person | 0 of 46 |
| Safety requirements | 44 |
| With at least one linked test | 46 |
| Verified on hardware | 0 of 46 (not run) |

The hardware column says how a requirement can be shown there: `bench` by a measurement, `target` by the
driver's calls on the microcontroller (no statement about the chip), `none` not at all.

A link is a claim that the test proves the requirement; a reviewer decides whether it does. The host
tests run against a model written from the datasheet, so a pass says nothing about a real chip.

## Matrix

| Requirement | Linked tests | Hardware |
| --- | --- | --- |
| [REQ-TMC9660-001](#req-tmc9660-001) | 2 | target: not run |
| [REQ-TMC9660-002](#req-tmc9660-002) | 3 | target: not run |
| [REQ-TMC9660-003](#req-tmc9660-003) | 2 | target: not run |
| [REQ-TMC9660-004](#req-tmc9660-004) | 3 | bench: not run |
| [REQ-TMC9660-005](#req-tmc9660-005) | 3 | target: not run |
| [REQ-TMC9660-006](#req-tmc9660-006) | 1 | bench: not run |
| [REQ-TMC9660-007](#req-tmc9660-007) | 2 | bench: not run |
| [REQ-TMC9660-008](#req-tmc9660-008) | 3 | target: not run |
| [REQ-TMC9660-009](#req-tmc9660-009) | 2 | target: not run |
| [REQ-TMC9660-010](#req-tmc9660-010) | 1 | bench: not run |
| [REQ-TMC9660-011](#req-tmc9660-011) | 4 | target: not run |
| [REQ-TMC9660-012](#req-tmc9660-012) | 3 | target: not run |
| [REQ-TMC9660-013](#req-tmc9660-013) | 1 | none |
| [REQ-TMC9660-014](#req-tmc9660-014) | 2 | none |
| [REQ-TMC9660-015](#req-tmc9660-015) | 4 | none |
| [REQ-TMC9660-016](#req-tmc9660-016) | 4 | none |
| [REQ-TMC9660-017](#req-tmc9660-017) | 2 | none |
| [REQ-TMC9660-018](#req-tmc9660-018) | 5 | bench: not run |
| [REQ-TMC9660-019](#req-tmc9660-019) | 4 | none |
| [REQ-TMC9660-020](#req-tmc9660-020) | 4 | none |
| [REQ-TMC9660-021](#req-tmc9660-021) | 1 | target: not run |
| [REQ-TMC9660-022](#req-tmc9660-022) | 3 | none |
| [REQ-TMC9660-023](#req-tmc9660-023) | 4 | bench: not run |
| [REQ-TMC9660-024](#req-tmc9660-024) | 4 | none |
| [REQ-TMC9660-025](#req-tmc9660-025) | 6 | bench: not run |
| [REQ-TMC9660-026](#req-tmc9660-026) | 3 | bench: not run |
| [REQ-TMC9660-027](#req-tmc9660-027) | 3 | bench: not run |
| [REQ-TMC9660-028](#req-tmc9660-028) | 3 | none |
| [REQ-TMC9660-029](#req-tmc9660-029) | 4 | none |
| [REQ-TMC9660-030](#req-tmc9660-030) | 2 | bench: not run |
| [REQ-TMC9660-031](#req-tmc9660-031) | 2 | none |
| [REQ-TMC9660-032](#req-tmc9660-032) | 3 | none |
| [REQ-TMC9660-033](#req-tmc9660-033) | 4 | none |
| [REQ-TMC9660-034](#req-tmc9660-034) | 3 | target: not run |
| [REQ-TMC9660-035](#req-tmc9660-035) | 2 | bench: not run |
| [REQ-TMC9660-036](#req-tmc9660-036) | 1 | none |
| [REQ-TMC9660-037](#req-tmc9660-037) | 1 | none |
| [REQ-TMC9660-038](#req-tmc9660-038) | 3 | none |
| [REQ-TMC9660-039](#req-tmc9660-039) | 1 | none |
| [REQ-TMC9660-040](#req-tmc9660-040) | 4 | none |
| [REQ-TMC9660-041](#req-tmc9660-041) | 2 | none |
| [REQ-TMC9660-042](#req-tmc9660-042) | 4 | target: not run |
| [REQ-TMC9660-043](#req-tmc9660-043) | 4 | none |
| [REQ-TMC9660-044](#req-tmc9660-044) | 3 | none |
| [REQ-TMC9660-045](#req-tmc9660-045) | 4 | none |
| [REQ-TMC9660-046](#req-tmc9660-046) | 2 | target: not run |

## Start

### REQ-TMC9660-001

The constructor is `noexcept`, stores the configuration, makes no port call and cannot fail.

- **Status:** proposed, version 1
- **Source:** Design decision (Kokeb Labs driver standard)

Tests:

- Constructor does no I/O; every call returns NotInitialized before the start (`tests/test_parameter.cpp`)
- The constructor keeps the Config and calls nothing; a bad Config is never sent (`tests/test_requirements.cpp`)

### REQ-TMC9660-002

`EnsureInitialized()` with an invalid `Config` returns `InvalidArgument` and makes no port call. An even device
address is invalid for TMCL and register mode over UART.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader; design decision
- **Safety requirement.** If it fails: A frame goes to another device, or a wait or limit is wrong.
- **Code:** `src/tmc9660.ipp`

Tests:

- Config validation rejects every out-of-range field (`tests/test_errors.cpp`)
- Start failures: bad Config sends nothing, wrong protocol, bus errors (`tests/test_parameter.cpp`)
- The constructor keeps the Config and calls nothing; a bad Config is never sent (`tests/test_requirements.cpp`)

### REQ-TMC9660-003

Before a successful start every call that needs the chip returns `NotInitialized` and sends nothing. No such call
starts or resets the chip as a side effect.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: A chip that was never checked is commanded.
- **Code:** `src/tmc9660.ipp`

Tests:

- Constructor does no I/O; every call returns NotInitialized before the start (`tests/test_parameter.cpp`)
- Deinitialize drops the pin and the driver refuses further calls (`tests/test_safety.cpp`)

### REQ-TMC9660-004

`EnsureInitialized()` succeeds only when the chip answers the identity `0x544D0001` in the configured mode. A
floating or garbled line is `NoDevice`, another identity is `DeviceIdMismatch`; the driver then stays uninitialised.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader, GetInfo; Parameter Mode Reference Manual rev 0, GetInfo; Register Mode
  Reference Manual rev 0, MCC_INFO_CHIP
- **Safety requirement.** If it fails: Another part, or nothing, is taken for the TMC9660 and commanded.
- **Code:** `src/tmc9660.ipp`

Tests:

- A chip of another type is DeviceIdMismatch at the end of the boot wait (`tests/test_start_edges.cpp`)
- A floating identity is NoDevice, another part's identity is DeviceIdMismatch (`tests/test_short_brake.cpp`)
- Identity mismatch in the bootloader (`tests/test_bootloader.cpp`)

### REQ-TMC9660-005

In parameter mode no write leaves the driver before exactly one TMCL frame layout has answered the read-only probe;
otherwise the start returns `Refused`.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, Communication; design decision
- **Safety requirement.** If it fails: A write lands on another parameter, for example a protection limit.
- **Code:** `src/tmc9660.ipp`

Tests:

- A configured layout the chip does not answer refuses the start; nothing is written (`tests/test_layout.cpp`)
- Auto refuses when both layouts are answered; an explicit one is then accepted (`tests/test_layout.cpp`)
- The probe sends reads only, and a bus failure in it is reported as such (`tests/test_layout.cpp`)

### REQ-TMC9660-006

A start never energises: it raises no DRV_EN, writes no commutation mode and sets no gate-driver enable.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: The motor moves or the bridge conducts at power-on.
- **Code:** `src/tmc9660.ipp`

Tests:

- A start energises nothing, in every mode, with and without a hardware reset (`tests/test_requirements.cpp`)

### REQ-TMC9660-007

With `Config::hardware_reset` the start drives DRV_EN low before it pulses RSTN, waits for the wake-up, and fails
when a pin cannot be driven.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Clock and Control Description; design decision
- **Safety requirement.** If it fails: The chip restarts with its gate driver enabled.
- **Code:** `src/tmc9660.ipp`

Tests:

- Hardware reset at start-up, with DRV\_EN low first (`tests/test_parameter.cpp`)
- Hardware reset: a pin that cannot be driven or released fails the start (`tests/test_survivors.cpp`)

## Drive enable

### REQ-TMC9660-008

`EnableDrive()` accepts only commutation modes 1 to the highest documented one; any other returns `InvalidArgument`
and sends nothing.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, COMMUTATION_MODE
- **Safety requirement.** If it fails: An undefined commutation mode drives the motor.
- **Code:** `src/tmc9660.ipp`

Tests:

- COMMUTATION\_MODE: only EnableDrive leaves System off; guards run before anything is energised
  (`tests/test_parameter.cpp`)
- EnableDrive accepts every commutation mode up to the highest (`tests/test_safety.cpp`)
- Nothing is sent when an argument is invalid, on every bus (`tests/test_safety.cpp`)

### REQ-TMC9660-009

`EnableDrive()` returns `DeviceFault` and energises nothing while `GENERAL_ERROR_FLAGS` or `GDRV_ERROR_FLAGS` is not
zero, or cannot be read.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, GENERAL_ERROR_FLAGS and GDRV_ERROR_FLAGS; design decision
- **Safety requirement.** If it fails: A faulty power stage is switched on.
- **Code:** `src/tmc9660.ipp`

Tests:

- COMMUTATION\_MODE: only EnableDrive leaves System off; guards run before anything is energised
  (`tests/test_parameter.cpp`)
- EnableDrive checks both fault words before it touches DRV\_EN (`tests/test_requirements.cpp`)

### REQ-TMC9660-010

`EnableDrive()` reads both flag words, then raises DRV_EN, then writes `COMMUTATION_MODE`.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, DRV_EN; design decision
- **Safety requirement.** If it fails: The bridge is energised before the fault check.
- **Code:** `src/tmc9660.ipp`

Tests:

- EnableDrive checks both fault words before it touches DRV\_EN (`tests/test_requirements.cpp`)

### REQ-TMC9660-011

When a step of `EnableDrive()` fails after DRV_EN was asked for, the drive is stopped before the error is returned,
also when the write may have reached the chip.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: A failed call leaves the motor driven.
- **Code:** `src/tmc9660.ipp`

Tests:

- EnableDrive drops DRV\_EN again when any step fails (`tests/test_parameter.cpp`)
- EnableDrive: a DRV\_EN that cannot be raised is dropped again (`tests/test_restart_mode.cpp`)
- EnableDrive: a failure after the COMMUTATION\_MODE write stops the drive, no hook (`tests/test_stop_repeat.cpp`)
- EnableDrive: a failure after the COMMUTATION\_MODE write stops the drive, with hook (`tests/test_stop_repeat.cpp`)

### REQ-TMC9660-012

Outside `EnableDrive()` no parameter-mode call leaves System off: `SetParam()` refuses a non-zero `COMMUTATION_MODE`
and `ScriptDownload()` refuses a script that writes it, each sending nothing.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: The motor is energised by a call that checks no fault flag.
- **Code:** `src/tmc9660.ipp`

Tests:

- COMMUTATION\_MODE: only EnableDrive leaves System off; guards run before anything is energised
  (`tests/test_parameter.cpp`)
- ScriptDownload refuses SAP and AAP of COMMUTATION\_MODE and sends nothing (`tests/test_hardening.cpp`)
- ScriptDownload still allows a stop and other parameters (`tests/test_hardening.cpp`)

### REQ-TMC9660-013

In register mode `WriteReg()` and `UpdateReg()` refuse to set an energising bit of `MCC_GDRV_HW` or
`MCC_PWM_CONFIG`; only `GateDriverStart()` sets them.

- **Status:** proposed, version 1
- **Source:** Register Mode Reference Manual rev 0, MCC_GDRV_HW and MCC_PWM_CONFIG; design decision
- **Safety requirement.** If it fails: The bridge is enabled without the start-up checks.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the refused write never reaches the chip; the host tests count the frames

Tests:

- Writes that energise the gate driver are refused outside GateDriverStart (`tests/test_register.cpp`)

## Gate driver

### REQ-TMC9660-014

`GateDriverStart()` returns `InvalidArgument` and sends nothing when a configuration word does not fit its register.

- **Status:** proposed, version 1
- **Source:** Register Mode Reference Manual rev 0, MCC_GDRV registers
- **Safety requirement.** If it fails: A truncated timing or protection word is applied.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the refused configuration never reaches the chip

Tests:

- GateDriverStart: invalid configuration sends nothing, a bus failure never leaves the outputs on
  (`tests/test_register.cpp`)
- GateDriverStart: the protection words must fit their registers (`tests/test_gate_driver.cpp`)

### REQ-TMC9660-015

`GateDriverStart()` returns `DeviceFault` without writing or clearing anything when a gate-driver fault or
undervoltage is latched (bootstrap flags excepted), and leaves the drive off.

- **Status:** proposed, version 1
- **Source:** Register Mode Reference Manual rev 0, MCC_GDRV_STATUS and MCC_GDRV_FAULT
- **Safety requirement.** If it fails: A start overrides a fault and destroys its evidence.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a latched gate-driver fault cannot be made safely on request

Tests:

- GateDriverStart ignores the bootstrap flags and starts after the evidence is cleared
  (`tests/test_gate_driver.cpp`)
- GateDriverStart refuses a latched status bit and leaves the evidence in place (`tests/test_gate_driver.cpp`)
- GateDriverStart: MCC\_GDRV\_FAULT bits 3:0, 19:16, 29 and 31 refuse, the others do not
  (`tests/test_gate_driver.cpp`)
- GateDriverStart: every MCC\_GDRV\_STATUS bit but the bootstrap flags refuses the start
  (`tests/test_gate_driver.cpp`)

### REQ-TMC9660-016

After the bootstrap wait `GateDriverStart()` enables fault reporting and protection and reads both back; a mismatch,
or a fault that latches during the start, is an error.

- **Status:** proposed, version 1
- **Source:** Register Mode Reference Manual rev 0, Protection Setup; design decision
- **Safety requirement.** If it fails: The stage runs without its overcurrent and short protection.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a shorted bridge is destructive; needs a fault-injection fixture

Tests:

- GateDriverStart refuses a condition that latches again after the clear (`tests/test_gate_driver.cpp`)
- GateDriverStart: STATUS\_EN and PROT\_EN are written after the bootstrap settle time
  (`tests/test_gate_driver.cpp`)
- GateDriverStart: a protection word the chip does not keep is VerifyFailed and switches off
  (`tests/test_gate_driver.cpp`)
- GateDriverStart: a trip right after the protections are on is DeviceFault and off (`tests/test_gate_driver.cpp`)

### REQ-TMC9660-017

Any failure after `GateDriverStart()` has begun to write ends with the drive switched off.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: A half-configured bridge stays enabled.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a bus failure at a chosen step cannot be made on the rig

Tests:

- GateDriverStart: a pin that cannot be driven stops the start and switches off (`tests/test_gate_driver.cpp`)
- GateDriverStart: whichever transfer fails, the stage ends switched off (`tests/test_gate_driver.cpp`)

## Stop

### REQ-TMC9660-018

`DisableDrive()` is never refused: in every state, also before a start and after a reset, it drives DRV_EN low and
then sends the stop of the protocol last proved.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, DRV_EN; design decision
- **Safety requirement.** If it fails: The motor cannot be stopped.
- **Code:** `src/tmc9660.ipp`

Tests:

- Deinitialize before any start still drops the pin (`tests/test_stop_paths.cpp`)
- DisableDrive in every mode and under every single bus failure always drops the pin (`tests/test_safety.cpp`)
- DisableDrive is never refused (`tests/test_parameter.cpp`)
- DisableDrive on SPI with an unseen reset: the stop is sent and confirmed (`tests/test_stop_paths.cpp`)
- SPI: the stops send their command first, never a probe in front of it (`tests/test_restart_mode.cpp`)

### REQ-TMC9660-019

A stop whose frame or reply fails is sent once more; in register mode both energising registers are then read back
and `VerifyFailed` is returned if one is still set.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: A lost stop is reported as done.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a lost frame at a chosen step cannot be made reliably

Tests:

- No DRV\_EN hook: a stop whose frame is lost is sent again, SPI and UART (`tests/test_stop_repeat.cpp`)
- Register-mode stop: a failed read-back is reported, whichever word (`tests/test_restart_mode.cpp`)
- Register-mode stop: two lost writes in a row are an error, the next enable is cleared (`tests/test_idle_pwm.cpp`)
- With a DRV\_EN hook a lost stop frame is sent again too (`tests/test_stop_repeat.cpp`)

### REQ-TMC9660-020

Without a DRV_EN hook the parameter-mode stop returns `Ok` only when `IDLE_MOTOR_PWM_BEHAVIOR` reads 1, setting it
first when needed.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, System Off and IDLE_MOTOR_PWM_BEHAVIOR
- **Safety requirement.** If it fails: System off keeps the PWM active and the stop says done.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** needs a board without a DRV_EN connection and a scope on the bridge

Tests:

- No DRV\_EN hook: a chip that keeps IDLE\_MOTOR\_PWM\_BEHAVIOR at 0 fails the stop (`tests/test_idle_pwm.cpp`)
- No DRV\_EN hook: a stop is never Ok while the PWM may still be driven, SPI and UART (`tests/test_idle_pwm.cpp`)
- No DRV\_EN hook: the stop switches the PWM off though IDLE\_MOTOR\_PWM\_BEHAVIOR was 0 (`tests/test_idle_pwm.cpp`)
- The stop forces IDLE\_MOTOR\_PWM\_BEHAVIOR to 1 even when the Config allows 0 (`tests/test_idle_pwm.cpp`)

### REQ-TMC9660-021

`SetParam(IDLE_MOTOR_PWM_BEHAVIOR, 0)` returns `Refused` unless `Config::allow_pwm_in_system_off` is set.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, IDLE_MOTOR_PWM_BEHAVIOR; design decision
- **Safety requirement.** If it fails: A later stop without DRV_EN leaves the PWM running.
- **Code:** `src/tmc9660.ipp`

Tests:

- SetParam(IDLE\_MOTOR\_PWM\_BEHAVIOR, 0) is Refused unless the Config allows it (`tests/test_idle_pwm.cpp`)

### REQ-TMC9660-022

Without a DRV_EN hook, a stop that cannot address what the chip runs (no proved protocol, or a bootloader that no
longer answers) does not return `Ok`.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: The caller believes the motor is stopped while an application drives it.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** needs a board without a DRV_EN connection and an unseen restart

Tests:

- No DRV\_EN hook and no proved protocol: DisableDrive() is not a silent Ok (`tests/test_restart_mode.cpp`)
- No DRV\_EN hook, bootloader adopted: the stop checks the bootloader still runs (`tests/test_start_follow.cpp`)
- No hook, bootloader adopted, unseen restart into an application: stop, then recover (`tests/test_start_edges.cpp`)

### REQ-TMC9660-023

`Deinitialize()` sends the full stop in every state and leaves the driver uninitialised.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: The drive stays on after the application gave the driver up.
- **Code:** `src/tmc9660.ipp`

Tests:

- Deinitialize after UnexpectedReset drops DRV\_EN and stops, SPI parameter mode (`tests/test_stop_paths.cpp`)
- Deinitialize after UnexpectedReset drops DRV\_EN and stops, UART parameter mode (`tests/test_stop_paths.cpp`)
- Deinitialize after UnexpectedReset drops DRV\_EN and zeroes the enables, register SPI
  (`tests/test_stop_paths.cpp`)
- Deinitialize drops the pin and the driver refuses further calls (`tests/test_safety.cpp`)

### REQ-TMC9660-024

`MotorStop()` sends the motor stop without a probe or canary read in front of it, and once more when it fails.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, MST; design decision
- **Safety requirement.** If it fails: The stop is held back by a check that fails.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the order of the frames is not visible without a bus analyser

Tests:

- MotorStop is never gated by a probe or a mode flag (`tests/test_safety.cpp`)
- MotorStop on SPI with an unseen reset and a chip that ignores the first command (`tests/test_stop_paths.cpp`)
- SPI: the stops send their command first, never a probe in front of it (`tests/test_restart_mode.cpp`)
- UART: MotorStop after a late reply is confirmed by its repeat (`tests/test_stop_repeat.cpp`)

### REQ-TMC9660-025

`ShortBrake()` never raises DRV_EN. It brakes (low-side FETs on) only when DRV_EN is high and `GDRV_ERROR_FLAGS`
reads zero; in every other state it coasts with the full stop and says which it did.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, COMMUTATION_MODE; design decision
- **Safety requirement.** If it fails: The caller is told the motor is braked while it coasts, or the bridge is
  enabled by a stop.
- **Code:** `src/tmc9660.ipp`

Tests:

- After a restart with a hardware reset, DRV\_EN is known low: ShortBrake coasts (`tests/test_short_brake.cpp`)
- ShortBrake outside parameter mode coasts: a stop is never refused (`tests/test_short_brake.cpp`)
- ShortBrake with DRV\_EN high brakes and leaves the pin alone (`tests/test_short_brake.cpp`)
- ShortBrake with DRV\_EN low never raises it and reports coast (`tests/test_short_brake.cpp`)
- ShortBrake with a latched gate-driver flag coasts: mode 0, DRV\_EN low (`tests/test_short_brake.cpp`)
- ShortBrake: a lost write is followed by the full stop; other modes send nothing (`tests/test_short_brake.cpp`)

### REQ-TMC9660-026

`IsDriveOff()` answers from what the chip reads back: `COMMUTATION_MODE` 0 in parameter mode, both energising
registers clear in register mode.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: A running drive is reported off.
- **Code:** `src/tmc9660.ipp`

Tests:

- IsDriveOff in parameter mode reads COMMUTATION\_MODE (`tests/test_short_brake.cpp`)
- IsDriveOff in register mode proves both energising registers clear (`tests/test_short_brake.cpp`)
- IsDriveOff needs an initialised driver in both modes (`tests/test_short_brake.cpp`)

## Faults and resets

### REQ-TMC9660-027

In parameter mode over SPI a `FIRST_CMD` status is `UnexpectedReset`: the driver becomes uninitialised and writes
nothing more.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, SPI status
- **Safety requirement.** If it fails: A write reaches a chip that lost its configuration.
- **Code:** `src/tmc9660.ipp`

Tests:

- A chip restart between the command and its reply request is seen (`tests/test_safety.cpp`)
- Parameter mode over SPI: after an unseen reset no call writes (`tests/test_safety.cpp`)
- Unseen reset over SPI: no write follows, the driver becomes uninitialised (`tests/test_parameter.cpp`)

### REQ-TMC9660-028

In parameter mode over UART a lost canary variable is `UnexpectedReset`, and the write that was about to be sent is
not sent.

- **Status:** proposed, version 1
- **Source:** design decision (ambiguity A7)
- **Safety requirement.** If it fails: A write reaches a chip that lost its configuration.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the rig uses SPI

Tests:

- Parameter mode over UART: the canary stops every write after an unseen reset (`tests/test_safety.cpp`)
- UART canary: a failed canary read is its own error, not a reset (`tests/test_hardening.cpp`)
- Unseen reset over UART: the canary stops the write (`tests/test_parameter.cpp`)

### REQ-TMC9660-029

In register mode over SPI a boot bit or a jumped datagram counter is `UnexpectedReset` and no write follows.

- **Status:** proposed, version 1
- **Source:** Register Mode Reference Manual rev 0, SPI reply
- **Safety requirement.** If it fails: A write reaches a chip that lost its configuration.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the rig runs parameter mode

Tests:

- Register SPI: a jump of the datagram counter is seen on every datagram of a call (`tests/test_hardening.cpp`)
- Register SPI: a lost datagram or a stray boot bit is a reset (`tests/test_register.cpp`)
- Register SPI: a reset between the baseline datagram and the next one is seen (`tests/test_survivors.cpp`)
- Register mode over SPI: after an unseen reset no write follows (`tests/test_safety.cpp`)

### REQ-TMC9660-030

With `Config::faultn_is_reset`, FAULTN low outside the bootloader is `UnexpectedReset` in `Service()` and before a
register-mode UART write.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, FAULTN; design decision (A18)
- **Safety requirement.** If it fails: A fault or restart goes unnoticed.
- **Code:** `src/tmc9660.ipp`

Tests:

- Register UART writes consult FAULTN when asked to; the stop does not (`tests/test_hardening.cpp`)
- Service: FAULTN and the heartbeat read (`tests/test_parameter.cpp`)

### REQ-TMC9660-031

`Service()` returns `UnexpectedReset` when `WATCHDOG_EVENT` appears that was not set at the start.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, GENERAL_ERROR_FLAGS
- **Safety requirement.** If it fails: A watchdog restart goes unnoticed.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a watchdog reset cannot be provoked from outside without a script

Tests:

- A WATCHDOG\_EVENT that was already set at the start is not a new reset (`tests/test_hardening.cpp`)
- Service sees a watchdog reset through WATCHDOG\_EVENT when the canary is off (`tests/test_hardening.cpp`)

### REQ-TMC9660-032

In the bootloader over SPI a session-start or resumed status is `UnexpectedReset`, its data is not returned and no
write follows.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader status
- **Safety requirement.** If it fails: Stale data is used, or a word is written after a restart.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the rig runs parameter mode

Tests:

- Bootloader SPI: a command with an effect is not sent first after an unseen reset (`tests/test_survivors.cpp`)
- Bootloader SPI: a read after an unseen reset is UnexpectedReset, not data (`tests/test_stop_repeat.cpp`)
- Bootloader SPI: a write after an unseen reset is not executed (`tests/test_hardening.cpp`)

### REQ-TMC9660-033

A start of the application whose write may have reached the chip is followed: the driver adopts the application,
stays in the bootloader that still answers, or speaks the application protocol for later stops.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader, START_MOTOR_CTRL; design decision
- **Safety requirement.** If it fails: A running application cannot be stopped.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** needs a reply lost at exactly the start write

Tests:

- A start whose reply is late on UART: the driver follows it, no silent stop (`tests/test_start_follow.cpp`)
- A start whose transfer fails on SPI or UART: the driver follows it, no silent stop (`tests/test_start_follow.cpp`)
- BlStartApplication: an application that does not identify itself is not adopted (`tests/test_hardening.cpp`)
- Boot-mode word written with START already set: a start, under either reading (A24) (`tests/test_start_follow.cpp`)

## Limits and commissioning

### REQ-TMC9660-034

`SetParam()` checks access, motor number, range and coded values against the parameter table; a bad one returns
`InvalidArgument` and sends nothing.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, parameter tables
- **Safety requirement.** If it fails: A current, voltage or speed limit is set to a wrong value.
- **Code:** `src/tmc9660.ipp`

Tests:

- Every parameter of Table 57 is reachable and validated (`tests/test_parameter.cpp`)
- Nothing is sent when an argument is invalid, on every bus (`tests/test_safety.cpp`)
- SetParam and GetParam: round trip, signs, validation sends nothing (`tests/test_parameter.cpp`)

### REQ-TMC9660-035

`SetParam(MOTOR_TYPE)` and `FactoryDefault()` are refused while `COMMUTATION_MODE` is not 0; `FactoryDefault()` also
needs `confirm`.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, MOTOR_TYPE and FactoryDefault; design decision
- **Safety requirement.** If it fails: The motor model changes while the bridge drives it.
- **Code:** `src/tmc9660.ipp`

Tests:

- COMMUTATION\_MODE: only EnableDrive leaves System off; guards run before anything is energised
  (`tests/test_parameter.cpp`)
- RamDebug, I/O, reference search, stored settings (`tests/test_parameter.cpp`)

### REQ-TMC9660-036

`BlWriteConfig()` and `BlStartApplication()` refuse to start with a reserved boot mode or a clock other than 40 MHz,
and write nothing.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader, Configuration
- **Safety requirement.** If it fails: An application starts with wrong timing.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the rig does not write the boot configuration

Tests:

- BlWriteConfig refuses an unsafe start and writes nothing (`tests/test_bootloader.cpp`)

### REQ-TMC9660-037

`BlWriteConfig()` changes the LDO configuration only with `allow_ldo_change`.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader, Configuration
- **Safety requirement.** If it fails: A supply voltage is changed and parts on the board are damaged.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a wrong LDO voltage can damage the rig

Tests:

- BlWriteConfig: LDO changes need allow\_ldo\_change (`tests/test_bootloader.cpp`)

### REQ-TMC9660-038

`BlWriteConfig()` writes the boot-mode word last, after every other word read back as written and, for a start, the
PLL reads locked.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Bootloader, Configuration; design decision
- **Safety requirement.** If it fails: The application starts from a half-written configuration.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the rig does not write the boot configuration

Tests:

- BlWriteConfig does not start the application while the PLL reads as unlocked (`tests/test_bootloader.cpp`)
- BlWriteConfig: a read-back mismatch stops before the boot-mode word (`tests/test_bootloader.cpp`)
- BlWriteConfig: the PLL must lock after a clock change (`tests/test_bootloader.cpp`)

### REQ-TMC9660-039

The driver never writes OTP or the configuration bank through `BlWrite32()`, and exposes no OTP burn.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, OTP and Errata; design decision
- **Safety requirement.** If it fails: The part is permanently misconfigured.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the refused write never reaches the chip

Tests:

- OTP and the configuration bank are never written through BlWrite32 (`tests/test_bootloader.cpp`)

### REQ-TMC9660-040

`ReturnToBootloader()` stops the drive first and sends `Boot` only after `COMMUTATION_MODE` reads 0.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, Errata, erratum 3
- **Safety requirement.** If it fails: The chip reboots with the bridge energised.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the rig does not leave parameter mode

Tests:

- Boot is not sent when the chip acknowledges the stop but stays on (erratum 3) (`tests/test_safety.cpp`)
- Boot with the system on never reaches the chip (`tests/test_safety.cpp`)
- ReturnToBootloader: a stop whose pin write fails sends no Boot (`tests/test_restart_mode.cpp`)
- ReturnToBootloader: system off first, then Boot, then the bootloader answers (`tests/test_parameter.cpp`)

### REQ-TMC9660-041

`PowerDown()` stops the drive first and sends no power-down command when that stop failed or saw a reset.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, power down; design decision
- **Safety requirement.** If it fails: The chip is put to sleep with the bridge driven.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the rig cannot make the stop fail

Tests:

- PowerDown does not go on after a stop that failed (`tests/test_survivors.cpp`)
- PowerDown switches off first and leaves the driver uninitialised (`tests/test_parameter.cpp`)

## Communication errors

### REQ-TMC9660-042

A failing port call is returned as `Bus` or `Timeout`, and a call that fails returns no value.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: A zero or stale value is taken as measured.
- **Code:** `src/tmc9660.ipp`

Tests:

- A failed transfer is Bus and the call returns no value (`tests/test_requirements.cpp`)
- Register-mode bus failures are reported and keep the driver usable (`tests/test_register.cpp`)
- Result carries a value only on success (`tests/test_errors.cpp`)
- UART replies: timeout, fault, bad checksum, wrong address (`tests/test_parameter.cpp`)

### REQ-TMC9660-043

A reply with a wrong checksum, address, host or echoed command is `BadReply` or `Crc` and its value is discarded.

- **Status:** proposed, version 1
- **Source:** 19-101926 rev 1, UART framing; Parameter Mode Reference Manual rev 0, reply format
- **Safety requirement.** If it fails: A corrupted or foreign value is used.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a corrupted reply cannot be injected on the rig

Tests:

- A UART reply from another host or another address is rejected (`tests/test_hardening.cpp`)
- A reply that echoes another command is BadReply, on SPI and UART (`tests/test_hardening.cpp`)
- Bootloader UART: CRC error, timeout, bus fault, wrong address (`tests/test_bootloader.cpp`)
- UART replies: timeout, fault, bad checksum, wrong address (`tests/test_parameter.cpp`)

### REQ-TMC9660-044

Over SPI only the reply request is repeated, at most `spi_reply_retries` times, then `Busy`; a command is never sent
twice by a retry.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, SPI status; 19-101926 rev 1, Bootloader status
- **Safety requirement.** If it fails: A command with an effect runs twice.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** a busy chip cannot be provoked on request

Tests:

- Bootloader SPI: BUSY never repeats the command, the model counts executions (`tests/test_survivors.cpp`)
- SPI replies: NOT\_READY and CHECKSUM\_ERROR repeat only the reply request (`tests/test_parameter.cpp`)
- The reply request is repeated spi\_reply\_retries times and no more (`tests/test_safety.cpp`)

### REQ-TMC9660-045

On UART, after a failed exchange the line is drained before the next request (a stop is sent first); when the drain
fails nothing is sent.

- **Status:** proposed, version 1
- **Source:** design decision
- **Safety requirement.** If it fails: A late reply answers the next request.
- **Code:** `src/tmc9660.ipp`
- **Not shown on hardware:** the rig uses SPI

Tests:

- A corrupted reply also resynchronises before the next request (`tests/test_resync.cpp`)
- A drain that fails leaves the line dirty: no stale reply answers a later read (`tests/test_resync.cpp`)
- A late reply does not shift the next read, with a port that does not flush (`tests/test_resync.cpp`)
- UART: DisableDrive after a failed exchange sends the stop first, parameter mode (`tests/test_idle_pwm.cpp`)

### REQ-TMC9660-046

An error status of the chip is returned as `Nack` and kept for `GetLastReply()`.

- **Status:** proposed, version 1
- **Source:** Parameter Mode Reference Manual rev 0, TMCL status codes

Tests:

- Nack: the chip's error status is reported and kept (`tests/test_parameter.cpp`)
- Register SPI: a failed request status is Nack (`tests/test_hardening.cpp`)
