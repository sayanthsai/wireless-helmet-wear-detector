# Wireless Helmet Wear Detector

Two ESP32 boards that check whether the rider is wearing the helmet and warn if it is not worn or is taken away.

**Board:** 2 x ESP32 Dev Module

## Photos

![Wireless Helmet Wear Detector photo](images/photo.png)

## Circuit diagram

![Wireless Helmet Wear Detector circuit diagram](images/circuit.png)

## How it works

- The helmet unit uses an IR sensor to detect the head and sends a signal to the bike every 2 seconds.
- When the key is turned on, the rider has 10 seconds to wear the helmet before the buzzer sounds.
- If the helmet signal is lost while the bike is off, it raises a theft alert.
- The bike unit makes its own WiFi network and shows a live status page.

## Wiring

| Part | Part pin | GPIO |
|---|---|---|
| Bike: key switch to GND | Signal | 21 |
| Bike: ON LED | + | 23 |
| Bike: OFF LED | + | 22 |
| Bike: buzzer | + | 15 |
| Bike: stop button to GND | Signal | 18 |
| Helmet: IR sensor | OUT | 23 |

Also connect power and ground for every part.

## Libraries

Use the esp32 board package by Espressif, version 3.x.

Install these from the Arduino Library Manager:

- ESP Async WebServer (ESP32Async)
- Async TCP (ESP32Async)
- ArduinoJson

## Setup

1. Each board has its own sketch: [`bike-unit`](bike-unit/bike-unit.ino), [`helmet-unit`](helmet-unit/helmet-unit.ino).
2. Replace these values in the code with your own:
   - `CHANGE_ME_1234` (the password for the network this device makes, at least 8 characters)
3. Upload the sketch and open the Serial Monitor to check that it starts.

## Notes

- Use the same WiFi name and password in both sketches.
