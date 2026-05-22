# RC Car

A four-wheel-drive radio-controlled car built end-to-end as a Bridgewater State
University Machine Shop project (Spring 2026). Mechanical, electrical, and
firmware are all in this repo.

Two L298N H-bridges drive four brushed 12 V gearmotors from an Arduino Uno R3,
which reads steering and throttle channels from a FlySky FS-GR3E receiver. The
chassis is a single laser-cut acrylic plate with 3D-printed motor brackets at
each corner. Steering is tank-style (left/right side speed difference) — there
is no servo or steering linkage.

## Hardware

| | |
| --- | --- |
| Microcontroller | Arduino Uno R3 (ATmega328P) |
| Motor drivers | 2 × WWZMDiB L298N |
| Motors | 4 × Dyna Engine 37D 12 V 200 RPM brushed DC, with encoders |
| Radio | FlySky FS-GT2 transmitter + FS-GR3E receiver |
| Battery | Lumenier 1300 mAh 3S 11.1 V LiPo, XT60 |
| Chassis | 203.2 × 304.8 × 6 mm cast acrylic, laser cut |
| Brackets | 3D printed PETG, modified from a stock 37D bracket to take #8-32 |

Full parts list with quantities and prices: [`docs/Bill_of_Materials.pdf`](docs/Bill_of_Materials.pdf).

## Wiring

### Arduino → L298Ns

L298N #1 drives the front pair (FL on OUT1/2, FR on OUT3/4). L298N #2 drives
the rear pair (RL on OUT1/2, RR on OUT3/4).

| Arduino pin | L298N pin | Role |
| --- | --- | --- |
| D5 | #1 ENA | FL PWM |
| D7 | #1 IN1 | FL dir A |
| D8 | #1 IN2 | FL dir B |
| D4 | #1 IN3 | FR dir A |
| D12 | #1 IN4 | FR dir B |
| D6 | #1 ENB | FR PWM |
| D9 | #2 ENA | RL PWM |
| A0 | #2 IN1 | RL dir A |
| A1 | #2 IN2 | RL dir B |
| A2 | #2 IN3 | RR dir A |
| A3 | #2 IN4 | RR dir B |
| D10 | #2 ENB | RR PWM |

### Receiver → Arduino

| Receiver pin | Arduino pin |
| --- | --- |
| CH1 signal | A4 |
| CH2 signal | A5 |
| V+ | 5V |
| GND | GND |

### Power

LiPo (XT60) splits into two pairs at a soldered splice and feeds the 12V/GND
screw terminals on both L298Ns. L298N #1's onboard 5V regulator powers the
Arduino and the receiver through a wire from its 5V terminal to Arduino 5V.

```
LiPo +  --splice--+-- L298N#1 12V
                  +-- L298N#2 12V

LiPo -  --splice--+-- L298N#1 GND
                  +-- L298N#2 GND --(chain)-- Arduino GND

L298N#1 5V --+-- Arduino 5V
             +-- Receiver V+
```

### Build gotchas

A few things that cost time to discover and worth recording:

* **Motor power wires on these specific motors are red and white, not red and
  black.** The black wire is encoder ground, not motor M2. The pinout is
  printed on the encoder PCB silkscreen: M1, GND, C2, C1, VCC, M2 from top to
  bottom of the 6-pin JST.
* **L298N #1 has its 5V regulator jumper installed; L298N #2 does not.** Only
  one regulator drives the shared 5V rail. Both jumpers on causes them to
  fight; the rail collapses.
* **Both EN jumpers (across the ENA/ENB header) are removed on both boards.**
  With them installed, EN is tied to 5V and PWM speed control does not work.
* **The receiver must be bound to the transmitter once.** Power the receiver
  with the bind plug installed on B/CH3, hold the bind button on the
  transmitter while flipping it on. Receiver LED goes solid when bound. Remove
  the bind plug. The pairing persists across power cycles.

## Firmware

Two sketches, both in `firmware/`. Open the folder in Arduino IDE, select
board "Arduino Uno", pick the right serial port, then upload.

### `rc_car_test1_receiver.ino`

A receiver-only diagnostic. Reads CH1 and CH2 with `pulseIn()` and prints
microsecond pulse widths to Serial at 9600 baud. No motors. Run this first to
verify the receiver is wired correctly: sticks centered should read ~1500 us,
full deflection swings between ~1000 and ~2000 us.

### `rc_car_drive.ino`

The main driving sketch. Reads steering (CH1) and throttle (CH2), mixes them
tank-style:

```
left  = throttle + steering
right = throttle - steering
```

Drives each motor through its IN1/IN2/EN pins on the appropriate L298N. A
center deadband prevents motor twitch at rest, and a failsafe kills the motors
if either receiver channel drops out (pulse width out of the 900–2100 us
range — happens when the transmitter is off or the radio link is lost).

Each motor has an `INVERT_*` flag at the top of the file. If a wheel spins
backwards on first run, flip its flag to `true` and re-upload — no rewiring
needed.

Other tunables at the top:

* `MAX_PWM` — speed cap, 0..255. Start low (~150), raise once it drives
  predictably.
* `PULSE_DEADBAND` — half-width of the center deadband in microseconds.
* `DEBUG_SERIAL` — set false to disable Serial output once you're done
  debugging.

## CAD

`cad/` contains the original laser-cut SVG, the bracket STL (used for printing
all four brackets), and STEP files for the chassis and bracket. The chassis
STEP was generated from the SVG hole coordinates using a Python build script
(not in this repo — the SVG is the source of truth and the STEP is a derivative
for assembly visualization in Fusion 360).

* `BradenAcrylicDrawing15.svg` — laser cutter source file. Sheet is 12 × 24 in;
  the car uses panel C (rightmost 8 × 12 in panel).
* `acrylic_chassis.step` — single-body 3D model of the cut plate with all
  holes through, for use as a base in Fusion 360 assemblies.
* `Edited_Final_Mount_for_Motor.stl` and `.step` — the 3D-printed motor
  bracket, modified from a stock 37D motor mount so its chassis-mounting holes
  accept #8-32 instead of M3.
* `37d-gearmotor-50-70-encoder.step` — the gearmotor model, used as reference
  geometry when laying out the bracket.

## License

MIT. See [`LICENSE`](LICENSE).
