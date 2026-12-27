# Bench wiring and calibration

[View circuit diagram](circuit-diagram.svg)

Disconnect power before wiring. Use a USB-powered classic ESP32 DevKit, low-voltage signal sources and common ground. Verify the entire waveform including its DC offset before attaching a signal. No transformer or mains connections are part of this diagram.

| Part | GPIO | Connection |
|---|---|---|
| Voltage simulator | 35 | 50 Hz sine, 1.65 V DC offset and 0.500 V RMS AC component |
| Current simulator | 34 | 50 Hz sine, 1.65 V DC offset and 0.300 V RMS AC component |
| Oil-level simulator | 32 | Adjustable 0.5–2.5 V DC from a low-voltage source |
| DS18B20 | 4 | 3V3, common GND, 4.7 kΩ from data to 3V3 |
| Manual reset | 23 | Normally open momentary button to GND, internal pull-up |
| Warning and fault | 26 and 27 | Each pin through its own 330 Ω resistor to LED anode. Cathodes to GND |
| Buzzer | 25 | Active-HIGH 3.3 V module with built-in driver, SIG to pin, 10 kΩ SIG to GND |
| Test relay | 33 | 3.3 V logic-compatible active-HIGH module with driver and flyback suppression. Fit 10 kΩ from IN to GND |
| Display | 21 SDA, 22 SCL | Select one option below |

Power the buzzer from 3V3 and the relay module from a separate low-voltage supply rated for that module. Share ground. Do not supply a coil from a GPIO. Use the relay contacts only to switch a test LED. Wire 3V3 to COM and NO through a 330 Ω resistor to the LED anode, with its cathode grounded. Leave NC open. Do not reuse the old active-LOW relay wiring.

For a 5 V PCF8574 LCD at 0x27 use a bidirectional I²C level shifter with 3.3 V on LV, 5 V on HV and a shared ground. Use pull-ups to each side's own rail. Connect the LCD to the HV side. Alternatively use a 3.3 V SSD1306 at 0x3C directly on the ESP32 bus.

## Calibrate with the relay disconnected

Keep ADC signals between 0.2 and 2.9 V at every instant. Use conditioned outputs only. Do not wire raw 5 V sensor outputs directly to these pins. The example scaling is for the specified signal simulators. It is not an ACS712 or ZMPT101B calibration.

1. Check the example sine waves with a scope. At the given settings the sketch should report approximately 12 model volts and 0.60 model amperes.
2. Verify a second input amplitude. For each channel adjust its scale by multiplying the old scale by the target model reading divided by the nonzero displayed reading.
3. Test 0.5 V, 1.5 V and 2.5 V on GPIO32 for approximately 0%, 50% and 100%. Compare temperature against a reference thermometer.
4. Verify GPIO33 remains LOW at startup and during a fault before adding the indicator relay. Press reset after three healthy seconds to arm it.

[ESP32 ADC documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html) · [DS18B20 wiring](https://learn.adafruit.com/using-ds18b20-temperature-sensor-with-wippersnapper/wiring)
