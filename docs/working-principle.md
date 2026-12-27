# Measurement and trip logic

Each bench scan samples both ADC channels over 200 ms. For each channel the sketch subtracts the squared mean from the mean square, takes the square root and applies the scale factor. This measures the AC component and removes the DC bias. The default window spans ten nominal 50 Hz cycles or twelve 60 Hz cycles. ADC errors, waveform distortion and irregular sampling affect accuracy.

## Demonstration settings

| Fault | Trigger | Mask |
|---|---|---|
| Low voltage | Below 10.5 model V | 1 |
| High voltage | Above 13.5 model V | 2 |
| High current | At least 1.2 model A | 4 |
| High temperature | At least 60 °C | 8 |
| Low level | At or below 20% | 16 |
| Input fault | Invalid probe, level range, ADC range, sample count or bias | 32 |

The active mask represents the current scan. The latch retains each fault bit until reset. For example, 12 means high current and high temperature. Serial Monitor shows both masks. The display shows one priority label.

Without an active trip, temperature at or above 50 °C, current at or above 1.0 model A or level below 30% gives a warning. A warning blocks arming but does not disconnect an already armed test LED. A trip de-energizes the relay, lights the fault LED and pulses the buzzer.

The controller starts disarmed. After three seconds of consecutive healthy readings, press and release the reset button. A held button does not repeatedly rearm. Power loss clears the stored fault history and returns the unit to its disarmed state.

The input checks cannot identify every disconnected or stuck sensor. The level input represents a simulated liquid level. No actual transformer operating limits are implied.
