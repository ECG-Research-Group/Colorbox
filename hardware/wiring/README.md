# Wiring

## Main connections

| Device                   | Perfboard connector  | Connections                                                                                                 | I2C address  |
| ------------------------ | -------------------- | ----------------------------------------------------------------------------------------------------------- | ------------ |
| EZO-RGB sensor           | **A1** / EZO adapter | TX / SDA → **D4** (`GPIO6`)<br>RX / SCL → **D5** (`GPIO7`)<br>GND → common GND<br>VCC → 3V3<br>INT → unused | `112 (0x70)` |
| SSD1306 OLED             | **J3**               | SDA → **D4** (`GPIO6`)<br>SCL → **D5** (`GPIO7`)<br>GND → common GND<br>VCC → 3V3                           | `60 (0x3C)`  |
| Read button (blue)       | **J1**               | First contact → **D1** (`GPIO3`)<br>Second contact → common GND                                             | —            |
| Calibrate button (green) | **J2**               | First contact → **D2** (`GPIO4`)<br>Second contact → common GND                                             | —            |

> Use NO (normally-open) buttons. Both inputs use `INPUT_PULLUP`: pressing a button connects its input to GND and produces a `LOW` reading.


## Connection Overview

![Labelled connection overview showing the EZO-RGB sensor, perfboard, and control panel](../../docs/images/01_connection-overview.png)


