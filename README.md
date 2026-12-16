# Garduino · Bounded irrigation controller

A worked extension of [anndgao/garduino](https://github.com/anndgao/garduino) under the inherited [CC0 dedication](LICENSE). The upstream sketch introduced moisture-controlled pumping. This fork separates sampling, decisions and output, and adds calibration telemetry, a manual arm command and host regression tests.

## Test without water

Build `garduino.ino` with the Arduino Uno AVR board selected. Open the serial monitor at 9,600 baud. The controller boots disarmed. Start with the pump disconnected and observe the command on A1. A0 is an ADC input only. The sketch assumes a sensor whose output increases with moisture, a 10-bit ADC and a separate active-high driver. A1 carries a logic signal only. Do not power a pump from an I/O pin. Confirm that the driver defaults off during reset before connecting an actuator.

| Serial field | Meaning |
| --- | --- |
| ms | Unsigned millisecond counter |
| adc | Latest raw reading |
| last_mean | Last complete 16-sample mean, initially zero |
| mode | 0 disarmed, 1 monitor, 2 water, 3 soak, 4 locked, 5 fault |
| pulses | Pulses started since arming |
| command | Logic command at report time, 0 or 1 |

Record representative dry and wet readings while disarmed. Set the four thresholds in `settings` in ascending order. The defaults 10, 200, 270 and 990 are example ADC counts. They do not indicate calibrated moisture percentages. A floating or failed sensor can still produce plausible readings. Brief pulses may fall between the one-second telemetry lines.

Send uppercase **A** to arm. **X** stops the current cycle and disarms. Once locked or faulted, re-arming requires X followed by A. Repeating A cannot silently reset the budget.

## Controller behavior

- Samples are at least 100 ms apart. The sum starts fresh for each 16-reading mean. A late loop takes one sample and never fabricates readings to catch up.
- Two dry windows start a pulse. A mean below 200 gives one vote, a mean of at least 270 clears all votes, and values between those thresholds retain the previous evidence.
- During a pulse, a raw reading at or above the wet threshold ends delivery immediately. A value outside the configured valid range latches a fault in every armed state.
- Each pulse lasts at most 1,000 ms plus loop latency under normal operation. Each is followed by at least 60 seconds of soak time. Three pulses exhaust one armed session even if a sensor remains dry.
- The example cap is three nominal seconds of output. Estimate volume only after measuring the actual pump flow at the installed head. Firmware timing does not protect against stalled software, power faults or a stuck driver. Use independent protection before unattended operation.

## Reproduce the checks

```sh
c++ -std=c++11 -Wall -Wextra -pedantic tests/controller.cpp -o controller-test
./controller-test
```

In a Visual Studio developer prompt, run `cl /W4 /WX /EHsc tests\controller.cpp`, then `controller.exe`. Test cases cover threshold equality, hysteresis, wet cutoff, sample cadence, invalid configurations, sensor faults, the session budget and millisecond wraparound. Another 400,000 seeded calls check timing and budget invariants. Host tests use the same controller as the Arduino sketch.

An Uno build using the AVR toolchain produced 3,590 bytes of program storage and 252 bytes of static RAM. These sizes vary by compiler and core. The build and simulated tests do not establish physical sensor calibration, delivered volume or pump performance.
