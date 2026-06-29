# Temperature & Humidity Monitor — ESP32

An ESP32-based embedded sensing system that continuously monitors ambient temperature and relative humidity, displays live readings on a 16×2 LCD, and sounds a piezo alert when temperature exceeds a user-defined threshold.

Built as part of an electrical engineering portfolio demonstrating embedded systems design, sensor interfacing, I2C communication, and firmware development on the ESP32 platform.

---

## Features

- Real-time temperature (°C) and relative humidity (%) readings via DHT22 sensor
- 16×2 character LCD display over I2C (PCF8574 backpack)
- Adjustable alert threshold via 10kΩ potentiometer (15°C – 40°C range)
- Audible piezo alert when temperature exceeds threshold
- LCD alternates between live readings and current threshold every 3 seconds
- Non-blocking firmware using `millis()` timing — no `delay()` in the main loop
- Serial output at 115200 baud for live monitoring and debugging

---

## Hardware

| Component | Part Number | Qty | ESP32 Pin |
|---|---|---|---|
| ESP32-WROOM-32E dev board | ESP32-WROOM-32E | 1 | — |
| DHT22 temperature & humidity sensor | AM2302 / Adafruit 385 | 1 | GPIO4, 3V3, GND |
| 16×2 LCD with I2C backpack | HD44780 + PCF8574 | 1 | GPIO21 (SDA), GPIO22 (SCL) |
| Potentiometer 10kΩ | P3A103-ND | 1 | GPIO34 (wiper), 3V3, GND |
| Piezo buzzer (active) | PS1240P02BT | 1 | GPIO25, GND |
| Resistor 10kΩ (optional pull-up) | CF14JT10K0CT-ND | 1 | DHT22 DATA → 3V3 |

### Wiring notes

- All peripheral VCC and GND pins are wired **directly to the ESP32's own 3V3 and GND pins** (point-to-point), not through shared breadboard bus bars. This eliminates the breadboard bus bar as a shared failure domain.
- GPIO34 is ADC1 input-only on the ESP32 — no internal pull-up available. The potentiometer's wiper drives it actively so no pull resistor is needed.
- The DHT22 module used has an onboard pull-up resistor. The optional external 10kΩ on the data line is redundant but harmless.

---

## Schematic

Two schematic revisions are documented:

| Revision | Description |
|---|---|
| Rev. 1 | Initial design — shared breadboard bus bar power distribution |
| Rev. 2 | Final design — point-to-point direct power wiring (recommended) |

See [`/schematic`](./schematic) for KiCad project files and [`/documentation`](./documentation) for the full engineering design document with both revisions.

---

## Firmware

### Requirements

**Arduino IDE** with the following installed:

- ESP32 board package by Espressif ([installation guide](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html))
- `DHT sensor library` by Adafruit (Library Manager)
- `Adafruit Unified Sensor` by Adafruit (dependency — install when prompted)
- `LiquidCrystal I2C` by Frank de Brabander (Library Manager)

### Upload

1. Open `firmware/TempHumidityMonitor_ESP32/TempHumidityMonitor_ESP32.ino` in Arduino IDE
2. Select `Tools → Board → ESP32 Arduino → ESP32 Dev Module`
3. Select the correct COM port under `Tools → Port`
4. Click Upload
5. Open Serial Monitor at **115200 baud** to see live sensor output

> **Note:** If upload fails immediately, hold the `BOOT` button on the ESP32 board while clicking Upload, then release once "Connecting…" appears in the console.

### Configuration

Two constants at the top of the sketch can be adjusted without changing any logic:

```cpp
const unsigned long READ_INTERVAL_MS  = 2000;  // DHT22 sample interval (min 2000)
const unsigned long DISPLAY_SWITCH_MS = 3000;  // LCD alternation interval
```

The I2C address defaults to `0x27`. If the LCD backlight is on but nothing displays, change it to `0x3F`:

```cpp
LiquidCrystal_I2C lcd(0x27, 16, 2);  // change 0x27 to 0x3F if blank
```

---

## Repository structure

```
TempHumidityMonitor-ESP32/
├── firmware/
│   └── TempHumidityMonitor_ESP32/
│       └── TempHumidityMonitor_ESP32.ino   # Main sketch
├── schematic/
│   ├── TempHumidityMonitor.kicad_pro       # KiCad project file
│   └── TempHumidityMonitor.kicad_sch       # Schematic file
├── documentation/
│   └── TempHumidityMonitor_Documentation.docx
├── assets/
│   └── (breadboard photos, schematic exports)
├── .gitignore
├── LICENSE
└── README.md
```

---

## Design decisions

**Point-to-point power wiring (Rev. 2)**
The initial design used shared breadboard bus bars to distribute 3.3V and GND. A latent open-circuit fault on the bus bar caused consistent DHT22 read failures (100% NaN) despite correct wiring topology. Rev. 2 routes each peripheral's power and ground as a dedicated point-to-point wire to the ESP32's own pins, eliminating bus bar continuity as a shared failure domain. See Section 4 of the engineering documentation for the full design rationale.

**Non-blocking timing**
The firmware uses `millis()` comparisons rather than `delay()` throughout the main loop. This keeps the potentiometer readable and the buzzer responsive even during the 2-second DHT22 sample interval.

**ASCII-only LCD strings**
The HD44780 character ROM does not support multi-byte UTF-8 characters. All strings passed to `lcd.print()` use plain ASCII only to prevent character buffer corruption.

---

## Known limitations

- No hysteresis on the alert threshold — the buzzer can chatter if temperature hovers near the setpoint. A ±0.5°C band is a recommended future addition.
- Threshold setting is not persisted across power cycles (resets to 28.0°C default on boot).
- `LiquidCrystal_I2C` generates an architecture warning on ESP32 — this is cosmetic and does not affect function.

---

## Future work

- Add hysteresis to the alert threshold
- Persist threshold via ESP32 NVS (non-volatile storage)
- Add Wi-Fi MQTT publishing for remote monitoring
- Migrate to OLED display for additional status information
- PCB layout using the Rev. 2 schematic as the basis

---

## License

MIT License — see [LICENSE](./LICENSE)

---

## Author

Angad — Electrical Engineering Portfolio
