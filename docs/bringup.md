# Hardware bring-up

Each PlatformIO environment under `src/bringup/` isolates one subsystem so a
hardware or wiring fault points to a single component. See [wiring.md](wiring.md)
for the pin map and harness connections.

## Prerequisites

- Seeed Studio XIAO ESP32-S3 Sense with FAT32 microSD card (≤ 32 GB)
- 0.96" SSD1306 I2C OLED wired to `3V3`, `GND`, `D4` (`SDA`), `D5` (`SCL`)
- 6 mm tactile button wired between `D0` and `GND`
- Included U.FL Wi-Fi antenna attached before running Wi-Fi tests
- USB-C **data** cable (charge-only cables will not enumerate a serial port)

Always unplug USB and disconnect battery power before changing wiring.

---

## 1. Board sanity

Verifies USB serial, ESP32-S3 boot, 8 MB flash, and 8 MB OPI PSRAM (required by
`esp_camera`).

```bash
pio run -e bringup_board -t upload
pio device monitor -e bringup_board
```

Expected output:

```text
=== Quest Camera / board sanity ===
chip:       ESP32-S3 rev 0, 2 core(s) @ 240 MHz
flash:      8 MB
psram:      found (8388608 bytes free of 8388608)
LED heartbeat: GPIO21 (active LOW).
alive: uptime 5 s, heap ... bytes, psram free ... bytes
```

If no serial port appears, hold **BOOT** (`B`) while plugging in USB-C to enter
the ROM bootloader, flash, then press **RESET** (`R`).

---

## 2. Camera & microSD

Seat the Sense expansion board onto the XIAO's rear B2B connector by pressing
evenly on the PCB edges until it clicks. Verify the camera FPC ribbon is seated
squarely under its black latch, then insert a FAT32 microSD card (≤ 32 GB).

![Mate the Sense board](img/sense-attach.png)

```bash
pio run -e bringup_camera_sd -t upload
pio device monitor -e bringup_camera_sd
```

Expected output:

```text
PSRAM: found (...)
SD: SDHC, 15193 MB
card root:
Ready. Send 'c' or Enter to capture.
/capture_000.jpg: 23145 bytes, 640x480, wrote 23145
```

Send `c` + Enter for another frame, then inspect the JPEG on a computer (peel
the green protective film off the lens if the image is green/blurry).

---

## 3. OLED display

Verify `VCC → 3V3` (never `5V`/`USB`), `GND → GND`, `SDA → D4`, `SCL → D5`.
Check the silkscreen labels printed on your OLED module—pin order varies across
vendors.

![XIAO pinout and wiring](img/pinout-wiring.png)

```bash
pio run -e bringup_oled -t upload
pio device monitor -e bringup_oled
```

Expected output:

```text
=== Quest Camera / OLED bring-up ===
GND->GND  VCC->3V3  SDA->D4  SCL->D5
I2C scan:
  device at 0x3C
OLED online at 0x3C (128x64)
```

The screen displays `Quest Camera`, the detected I2C address (`0x3C` or `0x3D`),
uptime, and a moving bottom bar. If the scan is empty, check `SDA`/`SCL`
ordering first; the sketch rescans every 5 s.

---

## 4. Shutter button

Wire two opposite-corner switch legs between `D0` (GPIO1) and `GND` (internal
pull-up enabled).

```bash
pio run -e bringup_button -t upload
pio device monitor -e bringup_button
```

Expected output:

```text
Level at boot: HIGH (released)
#1 down at 5321 ms
#1 up after 146 ms
```

If it reads `LOW` at boot with nothing pressed, the wires are on an internally
connected leg pair or `D0` is shorted to `GND`.

---

## 5. Wi-Fi radio (optional isolation test)

Attach the U.FL antenna first. To isolate Wi-Fi and NTP outside the main
firmware:

```bash
cp include/secrets.example.h include/secrets.h   # add a 2.4 GHz SSID/passphrase
pio run -e bringup_wifi -t upload
pio device monitor -e bringup_wifi
```

Expected: nearby network scan, successful 2.4 GHz STA join with IP and RSSI, and
an NTP UTC timestamp.

---

## 6. Product firmware & filesystem

Once the subsystems pass, flash the full firmware and LittleFS image (quest bank
+ pre-gzipped web UI):

```bash
pio run -t upload
pio run -t uploadfs
pio device monitor
```

1. `STATUS` should report `sd=OK` and `camera=OK`.
2. On first boot with no saved Wi-Fi profiles, the camera opens
   `QuestCam-XXXX` (password and QR shown on the OLED). Join it and open
   `http://192.168.4.1/`, or provision over serial with `NET ADD ssid|pass` and
   `NET RETRY`.
3. Once connected to a home 2.4 GHz network, scan the OLED QR code, open
   `http://questcam.local/`, or use the IP from `STATUS`.

---

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| No serial port | Charge-only cable or stuck bootloader | Use a data cable; hold `B` while plugging in |
| Upload fails | Port busy or wrong port | Close open monitors; check `pio device list` |
| `psram: NOT FOUND` | Wrong memory type flag | Keep `board_build.arduino.memory_type = qio_opi` in `platformio.ini` |
| OLED blank / empty I2C scan | `SDA`/`SCL` swapped, wrong pin order, or `VCC` not on `3V3` | Check module silkscreen; verify 3.3 V on `VCC` |
| OLED garbled / striped | 128×32 module instead of 128×64 | Set `kHeight = 32` in `src/bringup/oled_hello/main.cpp` |
| `SD.begin failed` | Card > 32 GB, exFAT, or Sense board not seated | Reformat FAT32 (≤ 32 GB); reseat card and Sense B2B connector |
| `esp_camera_init failed` | Camera FPC loose or PSRAM disabled | Reseat flex cable squarely under white connector latch |
| Wi-Fi scan weak or join fails | Missing U.FL antenna, 5 GHz-only SSID, or client isolation | Snap U.FL antenna down; use 2.4 GHz WPA2; disable AP/client isolation |
| Random resets on capture | Weak USB cable/port during camera + Wi-Fi peak | Use a shorter data cable or powered USB hub |
| Button stuck pressed | Wired to same internal switch pair | Move one wire to the diagonally opposite corner |
