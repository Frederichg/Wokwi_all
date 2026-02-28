# Lever Control — Wiring Guide (Point-to-Point)

> This is the "connect wire from A to B" version.
> No abstract schematics — just a list of every wire you need to run.

---

## COMPONENT LIST (label everything before you start)

```
Q1        NPN transistor 2N2222  (AND gate — LS Avant)
Q2        NPN transistor 2N2222  (AND gate — LS Arrière)
Q3        NPN transistor 2N2222  (relay driver)

D1        1N4007 diode           (bypass LS Avant)
D2        1N4007 diode           (bypass LS Arrière)
D5        1N4007 diode           (flyback — relay protection)

K1        DPDT relay 12V coil    (motor polarity reversal)

LS1       NC limit switch        (Avant — at front end of lever)
LS2       NC limit switch        (Arrière — at back end of lever)

SW1       Toggle switch SPST     (direction: forward / reverse)

LED1      Green LED              (power indicator)
LED2      Red LED                (safety — both limits open)

M1        DC Motor 12V           (the lever motor)

F1        Fuse 2A                (overcurrent protection)

R1        560Ω                   (LED1 current limiter)
R3        470Ω                   (LED2 current limiter)
R4        10kΩ                   (AND gate pull-up)
R5        10kΩ                   (Q1 base)
R6        10kΩ                   (Q2 base)
R7        1kΩ                    (Q3 base)
R8        10kΩ                   (LS1 sense pull-up)
R9        10kΩ                   (LS2 sense pull-up)
R10       10kΩ                   (Q3 base pull-down)
```

---

## TRANSISTOR PIN REFERENCE (2N2222, flat side facing you)

```
        ___________
       |  2N2222   |
       |  flat side|
       |___________|
        |    |    |
        E    B    C
      (left)(mid)(right)

    E = Emitter
    B = Base
    C = Collector
```

## DIODE PIN REFERENCE (1N4007)

```
    Band side = CATHODE (−)     No band = ANODE (+)

     ┌──────────────────┐
     │  █║              │
     │  █║   1N4007     │
     │  █║              │
     └──────────────────┘
      ↑                  ↑
    CATHODE (−)       ANODE (+)
```

## LED PIN REFERENCE

```
    Long leg  = ANODE (+)
    Short leg = CATHODE (−)
    Flat side of lens = CATHODE (−)
```

---

## POWER RAILS — Set up first

You need two rails on your breadboard (or PCB bus):

```
    RED rail   = +12V  (after fuse)
    BLACK rail = GND
```

---

## WIRING TABLE — Every single wire

Wire them in this order. Check off each one as you go.

### STEP 1: Power Input & Fuse

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 1 | 12V power supply (+) | F1 pin 1 | Red | Power in |
| 2 | F1 pin 2 | +12V rail (red) | Red | Fused power to rail |
| 3 | 12V power supply (−) | GND rail (black) | Black | Ground |

### STEP 2: Power LED (LED1 Green)

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 4 | +12V rail | R1 leg 1 (560Ω) | Red | Power to resistor |
| 5 | R1 leg 2 | LED1 ANODE (long leg) | Green | Resistor to LED |
| 6 | LED1 CATHODE (short leg) | GND rail | Black | LED to ground |

> ✅ Test: Apply 12V → Green LED should light up

### STEP 3: Relay Driver (Q3 + D5 + K1)

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 7 | +12V rail | K1 coil pin 1 | Red | Power to relay coil |
| 8 | K1 coil pin 2 | Q3 COLLECTOR (right leg) | Blue | Relay coil to transistor |
| 9 | Q3 EMITTER (left leg) | GND rail | Black | Transistor to ground |
| 10 | D5 CATHODE (band side) | +12V rail | Red | Flyback diode — band to +12V |
| 11 | D5 ANODE (no band) | Q3 COLLECTOR (= K1 coil pin 2) | Blue | Flyback diode — other end to coil |

> ⚠️ D5 protects Q3. The BAND side goes to +12V.

### STEP 4: Direction Switch → Q3 Base

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 12 | SW1 one terminal | +12V rail | Red | Switch power |
| 13 | SW1 other terminal | R7 leg 1 (1kΩ) | Yellow | Switch to base resistor |
| 14 | R7 leg 2 | Q3 BASE (middle leg) | Yellow | Base resistor to Q3 |
| 15 | Q3 BASE (middle leg) | R10 leg 1 (10kΩ) | Yellow | Pull-down resistor |
| 16 | R10 leg 2 | GND rail | Black | Pull-down to ground |

> ✅ Test: Flip SW1 → relay clicks ON/OFF

### STEP 5: DPDT Relay Cross-Wiring (Motor Polarity Inversion)

The DPDT relay has 8 pins. Here's the typical pin layout:

```
    K1 DPDT relay (top view, pins labeled):

    ┌─────────────────────────┐
    │                         │
    │  NC1    COM1    NO1     │   ← POLE 1
    │   ●      ●      ●      │
    │                         │
    │  COIL+         COIL−   │
    │   ●              ●     │
    │                         │
    │  NC2    COM2    NO2     │   ← POLE 2
    │   ●      ●      ●      │
    │                         │
    └─────────────────────────┘

    (Check YOUR relay's datasheet for exact pinout!)
```

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 17 | +12V rail | K1 NC1 | Red | Forward: +12V to motor |
| 18 | GND rail | K1 NO1 | Black | Reverse: GND to motor |
| 19 | GND rail | K1 NC2 | Black | Forward: GND to motor |
| 20 | +12V rail | K1 NO2 | Red | Reverse: +12V to motor |

> This is the "cross" that flips polarity:
> - Relay OFF → COM1 gets +12V (via NC1), COM2 gets GND (via NC2) → Motor Forward
> - Relay ON  → COM1 gets GND (via NO1), COM2 gets +12V (via NO2) → Motor Reverse

### STEP 6: Limit Switches + Bypass Diodes + Motor

This is the motor current path. Follow carefully.

```
    K1 COM1 ──→ LS1 ──→ MOTOR terminal 1
                                              MOTOR
    K1 COM2 ──→ LS2 ──→ MOTOR terminal 2
```

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 21 | K1 COM1 | LS1 terminal COM | Red/White | Relay pole 1 to limit switch 1 |
| 22 | LS1 terminal NC | MOTOR terminal 1 | Red/White | LS1 to motor |
| 23 | K1 COM2 | LS2 terminal COM | Blue/White | Relay pole 2 to limit switch 2 |
| 24 | LS2 terminal NC | MOTOR terminal 2 | Blue/White | LS2 to motor |

Now the bypass diodes (anti-parallel across each switch):

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 25 | D1 ANODE (no band) | LS1 terminal NC (= Motor side) | Orange | D1 bypasses LS1 |
| 26 | D1 CATHODE (band) | LS1 terminal COM (= K1 COM1 side) | Orange | D1 band toward relay |
| 27 | D2 ANODE (no band) | LS2 terminal COM (= K1 COM2 side) | Orange | D2 bypasses LS2 |
| 28 | D2 CATHODE (band) | LS2 terminal NC (= Motor side) | Orange | D2 band toward motor |

> ⚠️ **D1 and D2 are mounted in OPPOSITE directions!**
> - D1: band (cathode) points toward the **relay** (COM1)
> - D2: band (cathode) points toward the **motor**
> 
> This is what makes one diode bypass in forward and the other in reverse.

> ✅ Test: Both LS closed, apply 12V → Motor runs forward.
> Flip SW1 → Motor runs reverse.
> Open LS1 → Motor stops forward, still runs reverse (D1 bypass).

### STEP 7: Sense Pull-ups (R8, R9)

These create a clean HIGH signal when a limit switch opens.

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 29 | +12V rail | R8 leg 1 (10kΩ) | Red | Pull-up for LS1 sense |
| 30 | R8 leg 2 | LS1 NC terminal (= Motor side) | Orange | Sense point = motor side of LS1 |
| 31 | +12V rail | R9 leg 1 (10kΩ) | Red | Pull-up for LS2 sense |
| 32 | R9 leg 2 | LS2 NC terminal (= Motor side) | Orange | Sense point = motor side of LS2 |

> When LS1 is **closed**: motor side is connected to relay → sense is pulled to whatever voltage the relay provides → but also pulled LOW through the motor (low impedance path to GND).
> When LS1 is **open**: motor side is disconnected from relay → R8 pulls it to +12V → **HIGH**.

### STEP 8: AND Gate — Q1 and Q2 in series

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 33 | +12V rail | R4 leg 1 (10kΩ) | Red | Pull-up to +12V |
| 34 | R4 leg 2 | Q1 COLLECTOR (right leg) | Gold/Yellow | Pull-up to AND node |
| 35 | Q1 EMITTER (left leg) | Q2 COLLECTOR (right leg) | Gold/Yellow | Q1 feeds into Q2 (series!) |
| 36 | Q2 EMITTER (left leg) | GND rail | Black | Bottom of AND chain |

Now connect the bases (what "turns on" each transistor):

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 37 | R8 leg 2 (= LS1 sense point) | R5 leg 1 (10kΩ) | Orange | LS1 sense to Q1 base resistor |
| 38 | R5 leg 2 | Q1 BASE (middle leg) | Orange | Base resistor to Q1 |
| 39 | R9 leg 2 (= LS2 sense point) | R6 leg 1 (10kΩ) | Orange | LS2 sense to Q2 base resistor |
| 40 | R6 leg 2 | Q2 BASE (middle leg) | Orange | Base resistor to Q2 |

### STEP 9: Safety LED (LED2 Red)

| # | FROM | TO | WIRE COLOR | WHAT IT DOES |
|---|---|---|---|---|
| 41 | +12V rail | R3 leg 1 (470Ω) | Red | Power for safety LED |
| 42 | R3 leg 2 | LED2 ANODE (long leg) | Red | Resistor to LED |
| 43 | LED2 CATHODE (short leg) | Q1 COLLECTOR (= R4 leg 2) | Gold/Yellow | LED connects to AND node |

> **How it works:**
> - Normal (1 or 0 switches open) → AND node = HIGH (+12V) → no voltage difference across LED → **LED OFF**
> - Both switches open → both Q1+Q2 conduct → AND node = LOW (0V) → current flows +12V→R3→LED→node→Q1→Q2→GND → **LED ON** 🔴

> ✅ Test: Open both LS1 and LS2 → Red LED lights up!

---

## COMPLETE WIRING CHECKLIST

Print this and check off each wire:

```
STEP 1 — POWER
  [ ] Wire 1:  Power supply (+)  →  F1 pin 1
  [ ] Wire 2:  F1 pin 2          →  +12V rail
  [ ] Wire 3:  Power supply (−)  →  GND rail

STEP 2 — POWER LED
  [ ] Wire 4:  +12V rail         →  R1 (560Ω) leg 1
  [ ] Wire 5:  R1 leg 2          →  LED1 anode (long leg, green)
  [ ] Wire 6:  LED1 cathode      →  GND rail

STEP 3 — RELAY DRIVER
  [ ] Wire 7:  +12V rail         →  K1 coil pin 1
  [ ] Wire 8:  K1 coil pin 2     →  Q3 collector (right)
  [ ] Wire 9:  Q3 emitter (left) →  GND rail
  [ ] Wire 10: D5 cathode (band) →  +12V rail
  [ ] Wire 11: D5 anode          →  Q3 collector (= K1 coil 2)

STEP 4 — DIRECTION SWITCH
  [ ] Wire 12: SW1 terminal 1    →  +12V rail
  [ ] Wire 13: SW1 terminal 2    →  R7 (1kΩ) leg 1
  [ ] Wire 14: R7 leg 2          →  Q3 base (middle)
  [ ] Wire 15: Q3 base (middle)  →  R10 (10kΩ) leg 1
  [ ] Wire 16: R10 leg 2         →  GND rail

STEP 5 — RELAY CROSS-WIRING
  [ ] Wire 17: +12V rail         →  K1 NC1
  [ ] Wire 18: GND rail          →  K1 NO1
  [ ] Wire 19: GND rail          →  K1 NC2
  [ ] Wire 20: +12V rail         →  K1 NO2

STEP 6 — LIMIT SWITCHES + DIODES + MOTOR
  [ ] Wire 21: K1 COM1           →  LS1 COM terminal
  [ ] Wire 22: LS1 NC terminal   →  Motor terminal 1
  [ ] Wire 23: K1 COM2           →  LS2 COM terminal
  [ ] Wire 24: LS2 NC terminal   →  Motor terminal 2
  [ ] Wire 25: D1 anode          →  LS1 NC (motor side)
  [ ] Wire 26: D1 cathode (band) →  LS1 COM (relay side)
  [ ] Wire 27: D2 anode          →  LS2 COM (relay side)
  [ ] Wire 28: D2 cathode (band) →  LS2 NC (motor side)

STEP 7 — SENSE PULL-UPS
  [ ] Wire 29: +12V rail         →  R8 (10kΩ) leg 1
  [ ] Wire 30: R8 leg 2          →  LS1 NC terminal (motor side)
  [ ] Wire 31: +12V rail         →  R9 (10kΩ) leg 1
  [ ] Wire 32: R9 leg 2          →  LS2 NC terminal (motor side)

STEP 8 — AND GATE (Q1 + Q2)
  [ ] Wire 33: +12V rail         →  R4 (10kΩ) leg 1
  [ ] Wire 34: R4 leg 2          →  Q1 collector (right)
  [ ] Wire 35: Q1 emitter (left) →  Q2 collector (right)
  [ ] Wire 36: Q2 emitter (left) →  GND rail
  [ ] Wire 37: R8 leg 2 (LS1 sense) → R5 (10kΩ) leg 1
  [ ] Wire 38: R5 leg 2          →  Q1 base (middle)
  [ ] Wire 39: R9 leg 2 (LS2 sense) → R6 (10kΩ) leg 1
  [ ] Wire 40: R6 leg 2          →  Q2 base (middle)

STEP 9 — SAFETY LED
  [ ] Wire 41: +12V rail         →  R3 (470Ω) leg 1
  [ ] Wire 42: R3 leg 2          →  LED2 anode (long leg, red)
  [ ] Wire 43: LED2 cathode      →  Q1 collector (= R4 leg 2)

TOTAL: 43 wires / connections
```

---

## QUICK REFERENCE — What goes where on each component

### Q1 (2N2222) — AND gate, senses LS1
```
    LEFT  (E) → Q2 collector     [wire 35]
    MIDDLE(B) → R5 leg 2         [wire 38]
    RIGHT (C) → R4 leg 2         [wire 34]
                 + LED2 cathode   [wire 43]
```

### Q2 (2N2222) — AND gate, senses LS2
```
    LEFT  (E) → GND rail         [wire 36]
    MIDDLE(B) → R6 leg 2         [wire 40]
    RIGHT (C) → Q1 emitter       [wire 35]
```

### Q3 (2N2222) — Relay driver
```
    LEFT  (E) → GND rail         [wire 9]
    MIDDLE(B) → R7 leg 2         [wire 14]
                 + R10 leg 1      [wire 15]
    RIGHT (C) → K1 coil pin 2    [wire 8]
                 + D5 anode       [wire 11]
```

### D1 (1N4007) — Bypass on LS1
```
    BAND  (cathode) → LS1 COM (relay side)   [wire 26]
    NO BAND (anode) → LS1 NC (motor side)    [wire 25]
```

### D2 (1N4007) — Bypass on LS2
```
    BAND  (cathode) → LS2 NC (motor side)    [wire 28]
    NO BAND (anode) → LS2 COM (relay side)   [wire 27]
```

### D5 (1N4007) — Flyback on relay
```
    BAND  (cathode) → +12V rail              [wire 10]
    NO BAND (anode) → Q3 collector           [wire 11]
```

### LS1 (NC limit switch — Avant)
```
    COM terminal → K1 COM1                   [wire 21]
                   + D1 cathode (band)       [wire 26]
    NC terminal  → Motor terminal 1          [wire 22]
                   + D1 anode (no band)      [wire 25]
                   + R8 leg 2                [wire 30]
```

### LS2 (NC limit switch — Arrière)
```
    COM terminal → K1 COM2                   [wire 23]
                   + D2 anode (no band)      [wire 27]
    NC terminal  → Motor terminal 2          [wire 24]
                   + D2 cathode (band)       [wire 28]
                   + R9 leg 2                [wire 32]
```
