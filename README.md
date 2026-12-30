# Temperature Monitor | C++17

Personal embedded-software project by **Kemal Yılmaz**. Developed in October 2026 after a technical discussion about temperature monitoring; packaged and revalidated in December 2026 for technical review.

## Purpose

Read a TMP101-style temperature value through an abstract I2C transport, evaluate a software alarm with hysteresis, and report measurement freshness and sensor-health transitions independently. The project is a self-contained personal exercise, not production firmware or a company codebase.

## Quick start (Linux)

Requirements: a C++17 compiler (GCC or Clang), CMake >= 3.16, a build tool, and standard Linux I2C userspace headers. No external test framework or connected sensor is needed.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Run the deterministic demo separately:

```sh
./build/temperature_demo
```

The demo uses the same TMP101 decoder and monitor as the tests, with a mock I2C bus and injected timestamps instead of physical hardware. Its seven scripted samples also serve as a CTest smoke test.

## Architecture

```text
TemperatureMonitor (orchestrator)
  +-- ITemperatureSensor -> TemperatureSensor -> II2cBus
  |                                              +-- LinuxI2cBus
  |                                              +-- MockI2cBus
  +-- TemperatureAlarm (hysteresis state machine)

MonitorResult -> independent alarm and sensor-fault events, freshness, status
```

- **Transport abstraction:** the non-virtual I2C interface checks buffer arguments before dispatching; the Linux implementation owns its file descriptor (RAII), performs combined write/read transactions via `I2C_RDWR`, and maps errors to typed status values.
- **Sensor layer:** `TemperatureSensor` decodes a signed TMP101 register value and depends on `II2cBus`; the monitoring layer depends on the smaller `ITemperatureSensor` contract. Communication failures do not overwrite the output.
- **Alarm layer:** activation at or above the high threshold, clearance at or below the low threshold. Values within the hysteresis band preserve the current state. Events are emitted only on transitions.
- **Monitor layer:** a monotonic clock and injected timestamps make freshness logic testable. Communication errors preserve the last valid reading time and alarm state. Sensor-health and temperature-alarm events are independent; both can occur in one result.
- **Error and lifetime contracts:** typed results, `noexcept` interfaces, explicit non-copyable objects and non-owning references. The application owns dependencies and keeps them alive for the monitor's lifetime.

## Demo: fault, staleness and recovery

```text
Time(ms) | Input   | Alarm    | Alarm event | Sensor event | Freshness
0        | 68 C    | INACTIVE | -           | -            | FRESH
100      | 70 C    | ACTIVE   | ACTIVATED   | -            | FRESH
200      | 67 C    | ACTIVE   | -           | -            | FRESH
300      | timeout | ACTIVE   | -           | FAULT        | FRESH
1300     | timeout | ACTIVE   | -           | -            | STALE
1400     | 65 C    | INACTIVE | CLEARED     | RECOVERED    | FRESH
1500     | 72 C    | ACTIVE   | ACTIVATED   | -            | FRESH
```

At 1400 ms the alarm and sensor-fault transitions are returned together. A failed read never clears an active alarm; staleness is tracked separately from the alarm state.

## Tests and validation

| CTest target | What it covers |
| --- | --- |
| temperature_sensor_tests | Positive/negative/fractional decoding, communication failures, noexcept I2C contracts |
| linux_i2c_tests | Invalid path and non-I2C device handling |
| TemperatureAlarmTests | Thresholds, hysteresis, invalid measurements/configuration and reconfiguration |
| TemperatureMonitorTests | Sensor faults, freshness, recovery, invalid time and extreme timestamps |
| temperature_demo_smoke | Seven-step end-to-end mock I2C demo |

See `VALIDATION.md` for the verified result, reproducible commands and scope.

## Source layout

- `include/`: interfaces, driver, alarm and monitor contracts
- `src/`: implementations
- `tests/`: independent unit tests and mock I2C transport
- `main.cpp`: deterministic example consuming both monitor event types
- `CMakeLists.txt`: library, demo and CTest targets

## Scope and limitations

This is a single-threaded, polled Linux userspace exercise. The physical TMP101 configuration, hardware ALERT pin, target timing, production deployment and regulatory compliance are outside the verified scope. The decoder assumes a TMP101-style signed left-aligned temperature register at address 0x48; no configuration-register writes are included. Linux I2C backend tests do not prove electrical communication on a real bus. An injected non-finite reading is handled by sensor-health and alarm error reporting; the existing `MonitorStatus::AlarmError` contract is retained. Physical-device integration would be the next validation step.
