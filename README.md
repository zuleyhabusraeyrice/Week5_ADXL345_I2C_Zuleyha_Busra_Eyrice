\# Week 5 – ADXL345 I²C Digital Tilt Indicator



The Boardoza B-M032KG-EVM-R01 reads a three-axis ADXL345 accelerometer every 50 ms. Three LEDs show the direction of tilt along the X axis. Hysteresis keeps the LEDs from switching rapidly near a threshold.



\[Watch the hardware demonstration (MP4)](docs/demo.mp4)



\## Hardware and wiring



The board uses a Nuvoton M032KG8AE (Arm Cortex-M0). The logic analyzer shares ground with the board.



| ADXL345 | Board connector | Logic analyzer |

| --- | --- | --- |

| GND and SDO | J9 pin 1 (GND) | GND |

| VCC and CS | J9 pin 2 (3.3 V) | — |

| SCL | J9 pin 3 (PE.13) | D0 |

| SDA | J9 pin 4 (PC.8) | D1 |

| INT1 | J16 pin 2 (PB.0) | — |



\## Firmware



Open the `Hafta5\_I2C\_ADXL345` project in Eclipse, build it with the GNU Arm toolchain and launch the Nu-Link debug configuration. Press \*\*Resume\*\* to start sampling.



\- \*\*Singleton and object pattern\*\* — `ADXL345\_GetInstance()` returns one shared object with methods for initialization, device identification XYZ reads and tap detection. The object stores the I²C port, device address, scale and initialization flag. The driver handles register access so the application can work with measurements and events.

\- \*\*Startup\*\* — The expected device ID is `0xE5` (229). The driver sets the sensor to full resolution, ±2 g range and measurement mode.

\- \*\*Sampling\*\* — A 1 ms SysTick schedules a read every 50 ms. The driver uses bounded polling for I²C transfers and converts signed readings to g using 0.0039 g per count.



\## Tilt indication



| State | Entry condition from center | LED | Return threshold |

| --- | --- | --- | --- |

| Left | X < −0.35 g | LED5 (PF.8) | X ≥ −0.28 g |

| Center | −0.35 g ≤ X ≤ +0.35 g | LED6 (PF.7) | — |

| Right | X > +0.35 g | LED7 (PF.6) | X ≤ +0.28 g |



The previous state matters. At +0.31 g, the center LED stays on if the board started level. If the right LED was already on, it stays on until X falls to +0.28 g. The left side behaves symmetrically. During a five-second hold near each boundary, the LEDs showed no visible flicker.



If sensor initialization or a read fails, all three LEDs flash together with a 250 ms period. Restore the connection with power off, then restart the board.



\## Bonus — Single-tap interrupt



The ADXL345 signals a tap on INT1. A rising edge on PB.0 increments `tap\_irq\_count`. The main loop reads `INT\_SOURCE` to confirm the event and clear the interrupt. This keeps I²C transfers out of the interrupt handler.



The sensor checks all three axes with a 2 g threshold and a 20 ms maximum pulse duration. The application ignores repeat triggers for 250 ms after an accepted tap. Each accepted tap increments `tap\_count` and lights LED8 (PF.14) for 300 ms while tilt sampling continues.



\## I²C verification



The Logic 2 capture shows a write to address `0x53` selecting register `0x32` (DATAX0), followed by a repeated START and a six-byte read from the same device. The controller acknowledges the first five bytes and ends the read with NACK and STOP.



!\[ADXL345 six-byte burst read in Logic 2](docs/I2C\_Burst\_Read.png)



The captured bytes `13 00 F2 FF E1 00` decode to X = 19, Y = -14 and Z = 225 as signed little-endian values.



All 41 captured transactions followed the expected sequence. The 40 intervals between transaction starts ranged from 50.049 to 50.060 ms (mean 50.053 ms), within the required 47.5–52.5 ms range.



!\[I2C timing measurements](docs/ADXL345\_I2C\_Analiz.png)



\[Decoded measurements for all 41 transactions](docs/ADXL345\_41\_Paket.csv)



\## Unit tests



\*\*38/38 passed on Windows\*\* across two host-side test suites. Neither suite requires the board.



\### Tilt logic



\*\*15/15 passed\*\* on Windows with Visual Studio 2022. The \[test suite](tests/test\_tilt.c) calls `Tilt\_Update` from the firmware's `tilt.c` without connecting the board.



| Cases | Checks | Result |

| --- | --- | --- |

| 01–05 | Level, exact ±0.35 g boundaries and entry at ±0.36 g | 5/5 |

| 06–09 | Previous state retained at ±0.31 g | 4/4 |

| 10–13 | Return to center at ±0.28 g and ±0.27 g | 4/4 |

| 14–15 | Each side holds its state for 100 alternating samples near the threshold | 2/2 |



On Windows, run \[tests/run\_tests.cmd](tests/run\_tests.cmd) with Visual Studio C++ Build Tools or a Windows GCC compiler installed. The expected summary is `15/15 PASS`.



\### ADXL345 driver



\*\*23/23 passed\*\* using the production driver and a \[mock I²C controller](tests/driver/mock.c). Run \[tests/driver/run\_driver\_tests.cmd](tests/driver/run\_driver\_tests.cmd) on Windows. The \[driver tests](tests/driver/test\_driver.c) include the six bytes recorded in Logic 2.



| Cases | Checks | Result |

| --- | --- | --- |

| 01–04 | Singleton identity, initialization guard and device ID | 4/4 |

| 05–12 | NACK responses, timeouts and register readback failures | 8/8 |

| 13–15 | Reinitialization, tap settings and invalid output pointer | 3/3 |

| 16–20 | Burst sequence, signed values, conversion to g and interrupted transfers | 5/5 |

| 21–23 | Tap source, clearing on read and failed source reads | 3/3 |



The physical INT1 signal, LED response and 250 ms debounce were checked separately on the board.



\## Author



Zuleyha Busra Eyrice



