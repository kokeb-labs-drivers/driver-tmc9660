# Bench rig

A test you run on a real TMC9660, in about 10 minutes: it prints one line per requirement that the rig can show. **It
has not been run on hardware yet**, and the driver stays at level H0 until it has.

## Purpose

Show on a real chip the requirements that hardware can show, as the evidence for level H1
([Testing](testing.md#requirements-and-their-tests)). The log is the evidence: every result line names its requirement
([Verification](verification.md)).

## Equipment

| Item | Role |
| --- | --- |
| A TMC9660 board that starts parameter mode by itself after power-on | The part under test |
| ESP32-C6 development board | Runs the driver |
| Jumper wires, one of them easy to pull off (SDO) | The faults the operator makes |
| Logic analyser or oscilloscope (optional) | Records DRV_EN and the SPI bus beside the log |

**Do not connect a motor, and leave the bridge supply off** or current-limited. The only mode the test enables is the
low-side brake (`COMMUTATION_MODE` 1).

## Wiring

The wiring of [`examples/esp32`](../examples/esp32/README.md) (SCK, SDI, SDO, CSN, RSTN, DRV_EN, FAULTN), and one more
wire:

| Point | ESP32-C6 pin | Notes |
| --- | --- | --- |
| DRV_EN (at the TMC9660) | GPIO3 | Reads DRV_EN back, so that the test does not trust the pin it drives |

FAULTN is pulled to GND by hand in one step. It is an open-drain output of the chip, so this is harmless to it.

## Firmware

Commit first: the first log line carries the driver version and the commit, and a commit that ends in `-dirty` is no
evidence.

```bash
cd examples/esp32
. $IDF_PATH/export.sh                     # ESP-IDF v5.5
git submodule update --init scripts
./scripts/build_app.sh tmc9660_bench_test Release
./scripts/flash_app.sh flash_monitor tmc9660_bench_test Release | tee bench.log    # keep the whole file
```

The steps are in [`bench_test.hpp`](../examples/esp32/main/bench_test.hpp) and know nothing of ESP-IDF. The host test
`tmc9660_bench_test_check` runs the same steps against the chip model: a good chip passes all of them; DRV_EN stuck
high, an SDO that was not removed, a FAULTN that was not pulled and a chip that was not power-cycled each fail theirs.

## Steps and results

Follow the `>>` lines on the console: do what the line says and press Enter, or type `s` to skip. A skipped step prints
`SKIP`, never `PASS`. The run is good when the last line says `fail=0`.

`hw` lines are decided by the DRV_EN level, a value the chip reads back or a fault you make. `mcu` lines run the
driver's logic on the target and count its port calls; a failing transfer is simulated there, and they say nothing
about the chip.

| Requirement | Step | Passes when | Result |
| --- | --- | --- | --- |
| [048](verification.md#req-tmc9660-048) | SDO removed, then put back | No start without it; starts with it | not run |
| [049](verification.md#req-tmc9660-049) | Start | DRV_EN low, `COMMUTATION_MODE` 0 | not run |
| [049](verification.md#req-tmc9660-049) | Start with a hardware reset, DRV_EN raised beforehand | DRV_EN low when RSTN is asserted and afterwards | not run |
| [050](verification.md#req-tmc9660-050) | `EnableDrive(1)` | Flags read before DRV_EN rises; mode 1 | not run |
| [054](verification.md#req-tmc9660-054) | `DisableDrive()` | DRV_EN low, mode 0 | not run |
| [054](verification.md#req-tmc9660-054) | `Deinitialize()` while enabled | DRV_EN low, driver uninitialised | not run |
| [056](verification.md#req-tmc9660-056) | `ShortBrake()` enabled and stopped | Brake with DRV_EN high, coast with it low | not run |
| [057](verification.md#req-tmc9660-057) | `IsDriveOff()` braking and stopped | False, then true | not run |
| [058](verification.md#req-tmc9660-058) | Power-cycle the chip | `UnexpectedReset`, then no write | not run |
| [058](verification.md#req-tmc9660-058) | FAULTN to GND | `Service()` returns `UnexpectedReset` | not run |
| [060](verification.md#req-tmc9660-060) | `SetParam(MOTOR_TYPE)` while enabled | `Refused` | not run |
| 047, 048, 050, 051, 052, 059, 063 | Driver logic on the target (`mcu`) | As the line says | not run |

## Not covered

Every requirement marked "Not shown on hardware" in [Verification](verification.md) says why. The others are shown for
parameter mode over SPI only: their other modes, buses and failures are host tests. Also not covered: a
motor and a powered bridge, register mode, the bootloader, UART, the chip's own protections, timing on the pins and
interference. A FAIL is a finding: report it with the log, and do not change a limit to make it pass.
