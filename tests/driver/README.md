# ADXL345 driver tests

From Windows Explorer, open this folder and run **run_driver_tests.cmd** with Visual Studio 2022 C++ Build Tools or Windows GCC installed. The script builds in a temporary directory. A successful run ends with **23/23 PASS**. A failure returns a nonzero exit code.

On Linux or macOS, from the repository root run

```sh
cc -std=c11 -Wall -Wextra -Itests/driver -IHafta5_I2C_ADXL345/User \
  tests/driver/test_driver.c tests/driver/mock.c Hafta5_I2C_ADXL345/User/adxl345.c \
  -o /tmp/test_adxl345 && /tmp/test_adxl345
```

The tests compile the repository's driver directly. The local NuMicro.h replaces hardware registers and controller calls for this build only. Keep it outside the Eclipse project.

| Cases | Behavior |
| --- | --- |
| 1–4 | Singleton identity, initialization guard and device ID |
| 5–12 | NACK, stalled transfers and incorrect readback |
| 13–15 | Reinitialization, tap settings and null output |
| 16–20 | Burst protocol, signed data, g conversion and partial reads |
| 21–23 | Single-tap source, clearing and read failure |

The burst fixture uses the six bytes from the Logic 2 capture. The mock models the sensor's clear-on-read behavior. These tests cover the driver only. Physical interrupts, timing, LEDs and application debounce require separate checks.
