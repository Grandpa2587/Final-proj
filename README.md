# SmartFlow — TECH 117 Group Project

SmartFlow is an Arduino Uno traffic-light prototype. The current firmware monitors **two approaches** using two HC-SR04 ultrasonic sensors and controls two red/green signal pairs through two Arduino control pins and a 74HC04 inverter.

## Repository contents

- `index.html` — GitHub Pages project documentation.
- `styles.css` — responsive webpage styling and print layout.
- `smartflow_arduino_code.ino` — final two-sensor Arduino sketch.
- `prototype.webp` — main physical prototype photo. The webpage keeps the image ID `prototypeImage` because the print-cover script uses it.
- `smartflow-circuit.webp` — updated two-sensor circuit reference.
- `intersection-detail.webp` — close-up of the model intersection.
- `archive/` — previous single-sensor / four-sensor drafts and the earlier code screenshot, retained only for project history.

## Current firmware pin map

| Connection | Arduino pin |
|---|---:|
| Sensor 1 TRIG / ECHO | D3 / D2 |
| Sensor 2 TRIG / ECHO | D7 / D6 |
| Side 1 signal control | D11 |
| Side 2 signal control | D12 |
| Side 1 inverter | D11 → 74HC04 pin 1; pin 2 output → Side 1 red LED |
| Side 2 inverter | D12 → 74HC04 pin 3; pin 4 output → Side 2 red LED |
| 74HC04 supply | Pin 14 = +5 V; pin 7 = GND |

The code assumes each side-control pin drives that side's green LED directly and feeds a 74HC04 inverter whose output drives the corresponding red LED. Under that arrangement, HIGH means green and LOW means red; both controls LOW creates the all-red clearance interval. Confirm the actual gate/LED connections and current-limiting resistors on the breadboard before powering the circuit.

## Firmware behavior

- Vehicle detection threshold: 20 cm.
- Request confirmation: 1.5 seconds of continuous detection.
- All-red clearance interval: 1 second.
- Normal phase timer: 10 seconds.
- Sensor reads: sequential, with a 60 ms gap to reduce cross-talk.
- Serial Monitor: 9600 baud, status approximately every 500 ms.
- If both sensors or neither sensor detects a vehicle, the normal timed cycle continues.

## Preview locally

Open a terminal in this folder and run:

```bash
python -m http.server 8000
```

Then visit `http://localhost:8000`. A local web server is recommended so relative file paths behave the same way they do on GitHub Pages.

## GitHub Pages

For a repository named `Final-proj`, upload these files/folders to the repository root, then set **Settings → Pages → Deploy from a branch → main → /(root)**. The site will publish from `index.html`.
