# Cardboard Car

A car with a cardboard body that a person drives from a phone, over WiFi or Bluetooth. It uses an ESP32 and an L298N motor driver, and comes in three versions.

The two Bluetooth versions can also follow a line. For a car that only drives itself, see my line-follower-car project.

| Sketch | Control |
|---|---|
| `wifi_joystick_car` | Joystick web page served by the car over its own WiFi |
| `ble_car` | Bluetooth LE commands, plus IR line following |
| `bluetooth_classic_car` | Classic Bluetooth commands, plus IR line following |

## Pins

| Signal | WiFi version | Bluetooth versions |
|---|---|---|
| ENA, IN1, IN2 | 14, 27, 26 | 14, 27, 26 |
| ENB, IN3, IN4 | 32, 25, 33 | 32, 33, 25 |
| IR left, IR right | not used | 13, 34 |

IN3 and IN4 are swapped in the WiFi version. If a wheel turns the wrong way, swap them.

No extra libraries are needed beyond the ESP32 board package.

## WiFi settings

In the sketch folder, copy `secrets.example.h` to `secrets.h` and fill in your own values. Git ignores `secrets.h`, so your passwords stay on your computer.

## Status

I cleaned up the code for this repo. This version compiles, but it has not been tested on the real hardware since then.

## License

MIT. See [LICENSE](LICENSE).
