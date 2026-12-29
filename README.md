# ESP32 Transformer Health Monitor

A low-voltage classroom model for exploring AC measurements, temperature, simulated oil level and latched trips. Inject faults from Serial Monitor or use conditioned test signals. The relay drives a test LED only.

**[Arduino sketch](TransformerMonitor/TransformerMonitor.ino)** · [Wiring guide](hardware/pinout.md) · [Measurement and trip logic](docs/working-principle.md)

> This is a bench demonstrator. Never connect it to mains, a transformer or a real protection circuit. Its one-second scan is unsuitable for protective switching.

## Components Required

| Quantity | Component | Purpose |
| --- | --- | --- |
| 1 | Classic ESP32 DevKit and USB power/cable | Runs synthetic demo with no sensors |
| 1, optional | 16×2 I²C LCD (PCF8574 0x27) or 3.3 V SSD1306 OLED (0x3C) | Display; follow selected DISPLAY_TYPE |
| 1 if using 5 V LCD | Bidirectional I²C level shifter with appropriate pull-ups | Translates between 3.3 V and 5 V logic levels |
| 2 channels | Conditioned 50 Hz low-voltage sine sources with 1.65 V offset | Bench voltage and current simulators |
| 1 | Adjustable 0.5–2.5 V DC source | Bench oil-level simulator |
| 1 | DS18B20 and 4.7 kΩ resistor | Bench temperature and data pull-up |
| 1 | Normally-open momentary pushbutton | Manual reset |
| 3 | LEDs and 3 × 330 Ω resistors | Warning, fault and relay test load |
| 1 | 3.3 V active-HIGH buzzer module with onboard driver | Demonstration alert |
| 1 | 3.3 V logic-compatible active-HIGH relay module with driver and flyback suppression | Switch a test LED only |
| 2 | 10 kΩ resistors | Buzzer and relay input pull-downs |
| 1 | Separate low-voltage supply rated for relay module | Relay power |
| As needed | Breadboard, jumper wires, oscilloscope and reference thermometer | Bench wiring and calibration |

## Run a fault demonstration

1. Install **esp32 by Espressif Systems** in Arduino IDE. Open the single sketch in the TransformerMonitor folder and select a classic ESP32 DevKit.
2. For the default 16×2 LCD, install **LiquidCrystal I2C by Frank de Brabander** with the lcd.init() interface. For serial alone, set `DISPLAY_TYPE 0` to skip the display library. For an SSD1306 OLED set it to 2 and install Adafruit SSD1306 and Adafruit GFX.
3. Leave `DEMO_MODE 1` and `CLOUD_ENABLED 0`. Upload and open Serial Monitor at 115200 baud. Demo readings are synthetic and GPIO33 stays LOW even when the simulated state is RUN.
4. Wait five seconds and send **r**. Confirm RUN. Send **m** to simulate simultaneous high temperature and overcurrent. The latch should read 12. Send **r** while the fault remains and check that reset is denied.
5. Send **n**. Wait five seconds. The trip should remain latched until you send **r** again.

| Serial command | Simulated condition |
|---|---|
| n | Healthy inputs |
| w | Temperature warning |
| u / v | Undervoltage / overvoltage |
| c / t | Overcurrent / high temperature |
| l / f | Low oil level / invalid input |
| m | Combined overload and overheating |
| r | Request manual reset or initial arming |

## Bench mode

![ESP32 bench wiring](hardware/circuit-diagram.svg)

Follow the [pinout and calibration guide](hardware/pinout.md) before switching to `DEMO_MODE 0`. Install **OneWire** and **DallasTemperature**. In bench mode the physical reset button is required. The new active-HIGH test relay differs from the original active-LOW design.

## Optional ThingSpeak logging

Create eight channel fields in order: model voltage, model current, temperature, level percentage, latched fault mask, armed state, input validity and demo flag. On a private local copy only, enable `CLOUD_ENABLED` and configure SSID, PASSWORD, WRITE_KEY and ROOT_CA. Insert the current trusted PEM root for api.thingspeak.com between the raw string delimiters. Never commit credentials or disable TLS verification.

A background task attempts HTTPS updates every 20 seconds after Wi-Fi and clock synchronization. Invalid samples omit fields 1–4. Check the validity and demo flags before interpreting results. There is no historical upload queue. See the [ThingSpeak write API](https://in.mathworks.com/help/thingspeak/writedata.html).

## Verification

Host simulations with mocked I/O exercised the fault masks, combined trips, relay gating, healthy reset interval and RMS math on synthetic 50 Hz inputs. Physical hardware, the ESP32 toolchain, display libraries and live cloud uploads still require bench verification.

**Author** Sivasahoo · [Original project](https://github.com/sivashaoo/major-projects-/tree/main/transformer-health-monitoring)
