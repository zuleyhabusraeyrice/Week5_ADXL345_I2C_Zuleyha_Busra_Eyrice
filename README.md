# Week 5 – ADXL345 I²C Digital Tilt Indicator

The Boardoza B-M032KG-EVM-R01 reads a three-axis ADXL345 accelerometer every 50 ms. Three LEDs show the direction of tilt along the X axis. Hysteresis keeps the LEDs from switching rapidly near a threshold.

## Hardware and wiring

The board uses a Nuvoton M032KG8AE (Arm Cortex-M0). The logic analyzer shares ground with the board.

| ADXL345 | Board connector | Logic analyzer |
| --- | --- | --- |
| GND and SDO | J9 pin 1 (GND) | GND |
| VCC and CS | J9 pin 2 (3.3 V) | — |
| SCL | J9 pin 3 | D0 |
| SDA | J9 pin 4 | D1 |

## Firmware

Open the `Hafta5_I2C_ADXL345` project in Eclipse, build it with the GNU Arm toolchain and launch the Nu-Link debug configuration. Press **Resume** to start sampling.

- **Sensor driver** — `ADXL345_GetInstance()` returns one shared object with methods for initialization, device identification and XYZ reads.
- **Startup** — The expected device ID is `0xE5` (229). The driver sets the sensor to full resolution, ±2 g range and measurement mode.
- **Sampling** — A 1 ms SysTick schedules a read every 50 ms. The driver uses bounded polling for I²C transfers and converts signed readings to g using 0.0039 g per count.

## Tilt indication

| State | Entry condition from center | LED | Return threshold |
| --- | --- | --- | --- |
| Left | X < −0.35 g | LED5 | X ≥ −0.28 g |
| Center | Initial position at rest on a level surface | LED6 | — |
| Right | X > +0.35 g | LED7 | X ≤ +0.28 g |

If sensor initialization or a read fails, all three LEDs flash together. Restore the connection with power off, then restart the board.

## I2C verification

The Logic 2 capture shows a write to address `0x53` selecting register `0x32` (DATAX0), followed by a repeated START and a six-byte read from the same device. The controller acknowledges the first five bytes and ends the read with NACK and STOP.

![ADXL345 six-byte burst read in Logic 2](docs/I2C_Burst_Read.png)

The captured bytes `13 00 F2 FF E1 00` decode to X = 19, Y = -14 and Z = 225 as signed little-endian values.

All 41 captured transactions followed the expected sequence. The 40 intervals between transaction starts ranged from 50.049 to 50.060 ms (mean 50.053 ms), within the required 47.5–52.5 ms range.

![I2C timing measurements](docs/ADXL345_I2C_Analiz.png)

[Decoded measurements for all 41 transactions](docs/ADXL345_41_Paket.csv)

## Author

Zuleyha Busra Eyrice
