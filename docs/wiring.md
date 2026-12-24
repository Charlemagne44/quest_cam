# Hardware wiring & BOM

Reference pin map, harness runs, power/RTC hookup, and bill of materials for the
Quest Camera built on a Seeed Studio XIAO ESP32-S3 Sense.

## Core circuit (5 connections)

The camera, microSD slot, microphone, and U.FL antenna connector live on the
Sense expansion board. The base circuit adds only the 0.96" SSD1306 I2C OLED and
the tactile shutter button:

| Signal | XIAO pin | Destination | Notes |
|---|---|---|---|
| `3V3` | `3V3` | OLED `VCC` | 3.3 V only — never `5V`/`USB` |
| `GND` | `GND` | OLED `GND` + shutter leg 2 | Shared ground |
| `SDA` | `D4` (GPIO5) | OLED `SDA` | I2C (`0x3C` or `0x3D`) |
| `SCL` | `D5` (GPIO6) | OLED `SCL` | I2C |
| Shutter | `D0` (GPIO1) | shutter leg 1 | `INPUT_PULLUP`, also `EXT0` wake pin |

```text
 XIAO                 OLED                 Shutter
 3V3 ─────────────── VCC
 GND ─────────────── GND ──────────────── leg 2
 D4  ─────────────── SDA
 D5  ─────────────── SCL
 D0  ──────────────────────────────────── leg 1
```

Do not reuse the Sense board's SPI pins (`D8`/`D9`/`D10`) or microSD chip select
(`GPIO21`). Note that `GPIO21` is shared with the onboard user LED, so rely on
serial logs once microSD is mounted.

## Full pin map (including battery & RTC)

| Subsystem | XIAO pin | Notes |
|---|---|---|
| Camera / microSD | Sense B2B header | Reserved: `D8`/`D9`/`D10`, `GPIO21` (SD CS) |
| Wi-Fi antenna | U.FL socket | Fit before any Wi-Fi test |
| OLED (SSD1306) | `3V3`, `GND`, `D4`, `D5` | Read silkscreen — module pin order varies (`GND/VCC/SCL/SDA`, `VCC/GND/SCL/SDA`, etc.) |
| Shutter button | `D0` ↔ `GND` | Use two opposite-corner legs (open when released, closed when pressed) |
| LiPo battery | `BAT+` / `BAT−` back pads | `BAT−` is nearest USB-C, `BAT+` is the far pad; no reverse-polarity protection |
| PCF8523 RTC | `3V3`, `GND`, `D4`, `D5` | Shared I2C bus (`0x68`); `SQW` unused |
| Battery sense *(planned)* | `D1` (GPIO2) | `BAT+` through 100 kΩ / 100 kΩ divider + 100 nF |
| USB detect *(planned)* | `D3` (GPIO4) | `5V` through 100 kΩ / 100 kΩ divider + 100 nF (avoid `D2`/GPIO3 strapping pin) |
| Camera power gate *(contingency)* | `D6` (GPIO43) | Optional AO3401 P-FET on camera 3.3 V feed |

![XIAO pinout and wiring](img/pinout-wiring.png)

*Back of the XIAO showing the core 5-wire connections and Stage 4 power/RTC/sense
pins. Verify printed silkscreen labels on your board before connecting power.*

## Enclosure harness (Case v6)

Case v6 (`cad/quest_case_v6.scad`) is 28.0 mm deep with `STACK_STAND_H = 13.5 mm`
corner posts. That clears 28 AWG silicone wires soldered directly into the XIAO
through-holes and bent flat into the 5.3 mm service lane, **not** female Dupont
housings (~5 mm taller).

![Soldered harness](img/soldered-harness.png)

| Run | From | To | Suggested color | Length |
|---|---|---|---|---|
| 1 | XIAO `3V3` | OLED `VCC` (+ RTC `VCC`) | Red | 8–10 cm |
| 2 | XIAO `GND` | Shutter leg 2 | Black | 10–12 cm |
| 3 | Shutter leg 2 | OLED `GND` (+ RTC `GND`) | Black | 8–10 cm |
| 4 | XIAO `D4` | OLED `SDA` (+ RTC `SDA`) | Blue | 8–10 cm |
| 5 | XIAO `D5` | OLED `SCL` (+ RTC `SCL`) | Purple | 8–10 cm |
| 6 | XIAO `D0` | Shutter leg 1 | Yellow | 10–12 cm |
| 7 | XIAO `BAT+` | Battery `+` | Red | 10–12 cm |
| 8 | XIAO `BAT−` | Battery `−` | Black | 10–12 cm |

Leave a 2–3 cm service loop in the lane between the battery bay and XIAO stack,
and add strain relief at the PCB exits so flexing stays in the silicone wire.

<a id="stage-4-battery--rtc"></a>
## Battery, RTC & sense dividers

Full power architecture and sleep-current budget are in [power.md](power.md).

![Stage 4 power, RTC, and sense wiring](img/stage4-wiring.png)

### Battery & charger

- **Cell:** EEMB LP603449-PCM, 3.7 V, 1100 mAh typical (34.5 × 51 × 6.3 mm,
  protected).
- **Onboard charger:** XIAO SGM40567 linear charger (4.2 V, ~110 mA) via USB-C.
  The red charge LED flashes while charging and turns off when full.
- **Polarity:** There is no reverse-polarity protection on `BAT+`/`BAT−`. Verify
  polarity with a meter before mating any JST-PH pigtail (connector pin order
  varies between vendors).

### PCF8523 RTC

| RTC pin | XIAO pin | Notes |
|---|---|---|
| `VCC` | `3V3` | Not `5V`; breakout pull-ups reference `VCC` |
| `GND` | `GND` | Shared ground |
| `SDA` | `D4` (GPIO5) | Shared I2C bus with OLED |
| `SCL` | `D5` (GPIO6) | Shared I2C bus with OLED |
| `SQW` | — | Unconnected |

- Addresses do not conflict: OLED `0x3C`/`0x3D`, PCF8523 `0x68` (or RV-3028-C7
  `0x52` on a future PCB).
- The PCF8523 breakout includes its 32.768 kHz crystal and 10 kΩ I2C pull-ups;
  the OLED module typically has 4.7 kΩ pull-ups. Do not add a third pull-up pair.
- **Backup power (`VBAT`):** if running without a CR1220 coin cell (relying on
  `3V3` staying alive in deep sleep), leave the holder empty and tie its `+`
  contact to `GND` so `VBAT` does not float. If using a power switch or needing
  clock retention with the cell disconnected, install a CR1220 and leave `+`
  unjumpered.

### Planned voltage sense dividers

```text
BAT+ ── 100k ── D1 (GPIO2) ── 100k ── GND
                         └── 100nF ── GND

5V   ── 100k ── D3 (GPIO4) ── 100k ── GND
                         └── 100nF ── GND
```

## Pre-power continuity checklist (unpowered)

| Probe A | Probe B | Expected |
|---|---|---|
| XIAO `3V3` | OLED `VCC` (and RTC `VCC`) | Continuous |
| XIAO `GND` | OLED `GND` / shutter leg 2 / RTC `GND` | Continuous |
| XIAO `D4` | OLED `SDA` (and RTC `SDA`) | Continuous |
| XIAO `D5` | OLED `SCL` (and RTC `SCL`) | Continuous |
| XIAO `D0` | Shutter leg 1 | Continuous |
| `3V3` | `GND` | Open (no short) |
| `SDA` | `SCL` | Open |
| Shutter leg 1 | Shutter leg 2 | Open released, closed when pressed |

## Bill of materials

| Part | Specification | Notes |
|---|---|---|
| Microcontroller + camera | Seeed Studio XIAO ESP32-S3 Sense | Includes OV2640/OV3660 camera, microSD slot, U.FL antenna |
| Display | 0.96" SSD1306 128×64 I2C OLED | 4-pin module (`0x3C`/`0x3D`), 28 × 28 mm PCB |
| Shutter switch | 6 × 6 mm 4-pin tactile switch | Through-hole |
| Storage | microSD card ≤ 32 GB | Formatted FAT32 |
| Battery | EEMB LP603449-PCM | 3.7 V, 1100 mAh, 34.5 × 51 × 6.3 mm |
| RTC | PCF8523 I2C breakout (`0x68`) | Assembled breakout with crystal; optional CR1220 |
| Wiring | 28 AWG stranded silicone wire + heat shrink | 1.5–2 mm and 4–6 mm heat shrink |
| Enclosure | 3D-printed Case v6 (`cad/quest_case_v6.scad`) | PLA or PETG; see `cad/renders/v6/stl/` |
| Optional / planned | 4 × 100 kΩ, 3 × 100 nF, 100–220 µF, AO3401 P-FET | Sense dividers, rail bulk cap, optional camera gate |
