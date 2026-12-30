# Validation record

**30 December 2026.** Linux x86-64 host, GCC 14.2.0, CMake 4.5.2, C++17.
The package includes the October source snapshot and code-review fixes, a December deterministic demonstration, and documentation.

## Strict build

```sh
cmake -S . -B build-strict -DCMAKE_BUILD_TYPE=Debug \
  '-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror'
cmake --build build-strict
ctest --test-dir build-strict --output-on-failure
```

Result: 5/5 CTest targets passed, including the full demonstration.

## Sanitized build (GCC on Linux)

```sh
cmake -S . -B build-sanitized -DCMAKE_BUILD_TYPE=Debug \
  '-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined -no-pie'
cmake --build build-sanitized
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir build-sanitized --output-on-failure
```

Result: 5/5 CTest targets passed. No AddressSanitizer or UndefinedBehaviorSanitizer findings were reported in the executed tests. LeakSanitizer was disabled because leak detection is unavailable in this sandboxed host; leak detection is not claimed.

## Changes relative to the original October archive

The five files from the October code-review fix archive were applied: public I2C noexcept contracts, unsigned monotonic-time difference calculation, and regression cases for extreme timestamps and simultaneous events. A standalone mock-bus demo (`main.cpp`) and corresponding CTest smoke target were added for this December review package. The original driver/monitor/alarm architecture is preserved.

## Limitations

The checks were performed with mocked I2C input and Linux error-path tests. A real TMP101, kernel timing, hardware alert thresholds, and target-device validation have not been tested in this package. Host test results are not a claim of production qualification or MISRA compliance.
