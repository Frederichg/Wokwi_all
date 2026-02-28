# Lever Control — Hardware-Only PCB
## Schematic & Bill of Materials

---

## 1. System Overview

Pure hardware bi-directional lever control. No microcontroller required.
- **12V DC** motor driven via **DPDT relay** for polarity inversion
- **NC limit switches** with anti-parallel **bypass diodes**
- **NPN AND gate** safety circuit detects both limits open simultaneously
- **Flyback diode** protects relay driver transistor
- **Power LED** + **Safety LED** for visual status

---

## 2. Functional Blocks

### BLOCK A — Power Input
```
    J1 (12V DC Jack / Screw Terminal)
         │
         ├──── +12V rail ──── Fuse F1 (2A) ──── VCC
         │
         └──── GND rail ──────────────────────── GND
```

### BLOCK B — Power Indicator
```
    VCC ──── R1 (560Ω) ──── LED1 (Green, 3mm) ──── GND

    LED1 forward voltage ≈ 2.1V
    I_LED = (12 − 2.1) / 560 ≈ 18 mA ✓
```

### BLOCK C — Relay Driver (Polarity Inversion)
```
                         VCC (+12V)
                           │
                      ┌────┤
                      │  K1 Coil (DPDT 12V)
                      │    │
                      │  D5 ┤ (1N4007 flyback, cathode to VCC)
                      │    │
                      └────┤
                           │
                        (C) Q3 (2N2222)
                           │
                        (E) Q3
                           │
                          GND

    Direction Command ──── R7 (1kΩ) ──── (B) Q3

    Q3 OFF → relay de-energized → motor polarity = FORWARD
    Q3 ON  → relay energized    → motor polarity = REVERSE
```

**DPDT Relay Wiring (cross-connection for polarity inversion):**
```
          RELAY POLE 1                RELAY POLE 2
    ┌─────────────────────┐    ┌─────────────────────┐
    │  NC1 ── VCC         │    │  NC2 ── GND         │
    │  COM1 ─┐            │    │  COM2 ─┐            │
    │  NO1 ── GND         │    │  NO2 ── VCC         │
    └────────┼────────────┘    └────────┼────────────┘
             │                          │
             └──── MOTOR+ ──── M1 ──── MOTOR−
                   (via LS path)

    Relay OFF:  COM1→NC1(+12V)  COM2→NC2(GND)  → Motor FORWARD
    Relay ON:   COM1→NO1(GND)   COM2→NO2(+12V) → Motor REVERSE
```

### BLOCK D — Motor Path with Limit Switches & Bypass Diodes
```
    RELAY COM1
       │
       ├──── LS1 (NC) ────┤ ← Limit switch Avant
       │         │         │
       │       D1 (1N4007) │ ← Anti-parallel bypass
       │     (cathode→COM1)│
       │         │         │
       ├─────────┘         │
       │                   │
     MOTOR+              MOTOR−
       │                   │
       ├─────────┐         │
       │         │         │
       │       D2 (1N4007) │ ← Anti-parallel bypass
       │     (cathode→COM2)│
       │         │         │
       ├──── LS2 (NC) ────┤ ← Limit switch Arrière
       │
    RELAY COM2
```

**How the diodes work:**

| Direction | LS1 (Avant) | D1 | LS2 (Arrière) | D2 | Motor |
|---|---|---|---|---|---|
| FORWARD, running | Closed | Blocked | Closed | Blocked | ✅ Runs |
| FORWARD, hits front | **Open** | **Blocked** | Closed | Blocked | ❌ Stops |
| REVERSE from front | Open | **Bypasses** ✅ | Closed | Blocked | ✅ Runs |
| REVERSE, hits back | Closed | Blocked | **Open** | **Blocked** | ❌ Stops |
| FORWARD from back | Closed | Blocked | Open | **Bypasses** ✅ | ✅ Runs |
| Both open (fault) | Open | Blocked | Open | Blocked | ❌ Dead |

### BLOCK E — NPN AND Gate (Safety Detection)

Detects when **both** limit switches are open simultaneously (abnormal condition).

```
                    VCC (+12V)
                      │
                    R4 (10kΩ) ← Pull-up resistor
                      │
                      ├──── NODE ────┬──── R3 (220Ω) ──── LED2 (Red) ──── VCC
                      │              │
                   (C) Q1            │  (LED2: current flows VCC→R3→LED→NODE
                      │              │   when NODE is LOW)
    LS1 sense ─ R5 (10kΩ) ─ (B) Q1  │
                      │              │
                   (E) Q1            │
                      │              │ ← Test point TP1
                   (C) Q2            │
                      │              │
    LS2 sense ─ R6 (10kΩ) ─ (B) Q2  │
                      │
                   (E) Q2
                      │
                     GND
```

**Sense Signal Source:**
The base signals for Q1 and Q2 come from the **motor side** of each limit switch:
- When LS is **closed** (NC, normal): the sense point is connected to the motor circuit → depends on relay state, but effectively a low-impedance path
- When LS is **open** (limit hit): the sense point is floating on the motor side

For a clean logic signal on the PCB, add a **dedicated sense circuit** per limit switch:

```
    VCC ──── R8 (10kΩ) ──┬──── to R5 (Q1 base resistor)
                          │
                         LS1 (NC)
                          │
                         GND

    When LS1 closed: sense = GND (LOW)  → Q1 OFF
    When LS1 open:   sense = VCC (HIGH) → Q1 ON via R5
```
Same for LS2 with R9 (10kΩ) feeding Q2 via R6.

**AND Gate Truth Table:**

| LS1 (Avant) | LS2 (Arrière) | Q1 | Q2 | NODE | LED2 (Safety) |
|---|---|---|---|---|---|
| Closed | Closed | OFF | OFF | HIGH (pulled up) | OFF |
| **Open** | Closed | ON | OFF | HIGH (Q2 blocks) | OFF |
| Closed | **Open** | OFF | ON | HIGH (Q1 blocks) | OFF |
| **Open** | **Open** | ON | ON | **LOW** (both conduct) | **ON** 🔴 |

### BLOCK F — Direction Command Input

Simple toggle switch or external signal:
```
    VCC ──── SW1 (SPST toggle) ──── R7 (1kΩ) ──── (B) Q3
                                         │
                                        R10 (10kΩ) ← Pull-down
                                         │
                                        GND

    SW1 open:   Q3 base LOW  → relay OFF → FORWARD
    SW1 closed: Q3 base HIGH → relay ON  → REVERSE
```

---

## 3. Complete Schematic (Net List)

```
NET: VCC (+12V)
  J1 pin 1 (power input +)
  F1 pin 1
  R1 pin 1 (power LED)
  K1 coil pin 1 (relay)
  D5 cathode (flyback)
  R4 pin 1 (AND gate pullup)
  R3 pin 1 (safety LED current source — see note)
  R8 pin 1 (LS1 sense pullup)
  R9 pin 1 (LS2 sense pullup)
  K1 NC1 (relay contact)
  K1 NO2 (relay contact)
  SW1 pin 1 (direction switch)

NET: GND (0V)
  J1 pin 2 (power input −)
  R1-LED1 cathode (power LED)
  Q3 emitter
  Q2 emitter (AND gate)
  K1 NO1 (relay contact)
  K1 NC2 (relay contact)
  R10 pin 2 (Q3 pull-down)
  LS1 pin 2 — NC terminal to GND (sense)
  LS2 pin 2 — NC terminal to GND (sense)

NET: RELAY_COIL_LOW
  K1 coil pin 2
  D5 anode (flyback)
  Q3 collector

NET: Q3_BASE
  R7 pin 2
  Q3 base
  R10 pin 1

NET: DIR_CMD
  SW1 pin 2
  R7 pin 1

NET: MOTOR_A (to motor terminal 1)
  K1 COM1
  LS1 — common terminal
  D1 — one end

NET: MOTOR_NODE_A (between LS1 and motor)
  LS1 — NO terminal (motor side)
  D1 — other end
  M1 terminal 1
  R8 pin 2 (sense for Q1)

NET: MOTOR_B (from relay to LS2)
  K1 COM2
  LS2 — common terminal
  D2 — one end

NET: MOTOR_NODE_B (between LS2 and motor)
  LS2 — NO terminal (motor side)
  D2 — other end
  M1 terminal 2
  R9 pin 2 (sense for Q2)

NET: AND_NODE
  R4 pin 2
  Q1 collector
  R3 pin 2 (or LED2 cathode side — see note)
  TP1 (test point)

NET: Q1_BASE
  R5 pin 2
  Q1 base

NET: Q1_SENSE_IN
  R8 pin 2 (same as MOTOR_NODE_A)
  R5 pin 1

NET: Q2_BASE
  R6 pin 2
  Q2 base

NET: Q2_SENSE_IN
  R9 pin 2 (same as MOTOR_NODE_B)
  R6 pin 1

NET: Q1_E_Q2_C
  Q1 emitter
  Q2 collector

NET: SAFETY_LED
  R3 pin 2
  LED2 anode

NET: SAFETY_LED_CATHODE
  LED2 cathode
  AND_NODE (connected to R4 pin 2 / Q1 collector)
```

> **Note on Safety LED wiring:** LED2 is wired as:
> `VCC → R3 (220Ω) → LED2 anode → LED2 cathode → AND_NODE`
> When AND_NODE = LOW (danger), current flows VCC→R3→LED2→NODE→Q1→Q2→GND → LED lights up.
> When AND_NODE = HIGH (normal), no voltage differential → LED stays off.

---

## 4. Bill of Materials (BOM)

### Connectors & Mechanical

| Ref | Qty | Description | Value/Rating | Package | Notes |
|---|---|---|---|---|---|
| J1 | 1 | DC power input | Screw terminal 2-pos | 5.08mm pitch | Or DC barrel jack |
| J2 | 1 | Motor output | Screw terminal 2-pos | 5.08mm pitch | To motor wires |
| J3 | 1 | Limit switch header (LS1) | Screw terminal 3-pos | 5.08mm pitch | COM, NC, NO |
| J4 | 1 | Limit switch header (LS2) | Screw terminal 3-pos | 5.08mm pitch | COM, NC, NO |
| TP1 | 1 | Test point | — | Through-hole pad | AND gate node |
| F1 | 1 | Fuse holder + fuse | 2A slow-blow | 5×20mm | Over-current protection |

### Switches (off-board, panel-mount)

| Ref | Qty | Description | Rating | Notes |
|---|---|---|---|---|
| LS1 | 1 | NC micro limit switch (Avant) | 5A 125VAC min | Panel/lever mount |
| LS2 | 1 | NC micro limit switch (Arrière) | 5A 125VAC min | Panel/lever mount |
| SW1 | 1 | SPST toggle switch (Direction) | 3A 12VDC min | Panel mount |

### Semiconductors

| Ref | Qty | Description | Package | Datasheet Value |
|---|---|---|---|---|
| Q1 | 1 | NPN transistor (AND gate) | TO-92 | 2N2222A (or PN2222A) |
| Q2 | 1 | NPN transistor (AND gate) | TO-92 | 2N2222A (or PN2222A) |
| Q3 | 1 | NPN transistor (relay driver) | TO-92 | 2N2222A (or TIP120 if relay >150mA) |
| D1 | 1 | Rectifier diode (LS1 bypass) | DO-41 | 1N4007 (1A, 1000V) |
| D2 | 1 | Rectifier diode (LS2 bypass) | DO-41 | 1N4007 (1A, 1000V) |
| D5 | 1 | Rectifier diode (flyback) | DO-41 | 1N4007 (1A, 1000V) |
| LED1 | 1 | Green LED (power) | 3mm or 5mm | Vf ≈ 2.1V, 20mA |
| LED2 | 1 | Red LED (safety) | 3mm or 5mm | Vf ≈ 1.8V, 20mA |

### Resistors (all 1/4W, 5% tolerance, through-hole)

| Ref | Qty | Value | Purpose | Power Calc |
|---|---|---|---|---|
| R1 | 1 | 560Ω | Power LED current limiter | (12−2.1)/560 = 18mA → 0.18W ✓ |
| R3 | 1 | 220Ω | Safety LED current limiter | (12−1.8−0.7)/220 ≈ 43mA → use 330Ω for 29mA, or 470Ω for 20mA |
| R4 | 1 | 10kΩ | AND node pull-up | Negligible power |
| R5 | 1 | 10kΩ | Q1 base resistor | Negligible power |
| R6 | 1 | 10kΩ | Q2 base resistor | Negligible power |
| R7 | 1 | 1kΩ | Q3 base resistor (relay driver) | ~11mA into base → ~0.12W ✓ |
| R8 | 1 | 10kΩ | LS1 sense pull-up | Negligible power |
| R9 | 1 | 10kΩ | LS2 sense pull-up | Negligible power |
| R10 | 1 | 10kΩ | Q3 base pull-down | Ensures relay off when SW1 floating |

> **Note on R3:** At 12V supply with 220Ω, the LED current through the safety LED will be high. **Recommend R3 = 470Ω** for ~20mA. Updated in totals below.

### Relay

| Ref | Qty | Description | Coil | Contact Rating | Package |
|---|---|---|---|---|---|
| K1 | 1 | DPDT relay | 12VDC coil, ~40mA | 10A 250VAC / 10A 30VDC min | Through-hole PCB mount |

Suggested parts: Omron G2R-2-12VDC, Finder 40.52, or Hongfa HF115F-012-2ZS4

### Motor

| Ref | Qty | Description | Notes |
|---|---|---|---|
| M1 | 1 | DC Motor 12V | Off-board, connected via J2 |

### Optional / Recommended

| Ref | Qty | Description | Purpose |
|---|---|---|---|
| C1 | 1 | 100µF 25V electrolytic | Power supply decoupling |
| C2 | 1 | 100nF ceramic | High-frequency noise filtering |
| D3, D4 | 2 | 1N4007 | Across motor terminals (flyback/snubber) |

---

## 5. BOM Summary — Shopping List

| Qty | Component | Value | Total Needed |
|---|---|---|---|
| 3 | 2N2222A NPN transistor (TO-92) | — | Q1, Q2, Q3 |
| 3 | 1N4007 rectifier diode | 1A 1000V | D1, D2, D5 |
| 1 | Green LED 3mm | — | LED1 |
| 1 | Red LED 3mm | — | LED2 |
| 1 | Resistor 470Ω 1/4W | ±5% | R3 |
| 1 | Resistor 560Ω 1/4W | ±5% | R1 |
| 1 | Resistor 1kΩ 1/4W | ±5% | R7 |
| 6 | Resistor 10kΩ 1/4W | ±5% | R4, R5, R6, R8, R9, R10 |
| 1 | DPDT relay 12VDC coil | PCB mount | K1 |
| 1 | Fuse holder + 2A fuse | 5×20mm | F1 |
| 2 | Screw terminal 2-pos | 5.08mm | J1, J2 |
| 2 | Screw terminal 3-pos | 5.08mm | J3, J4 |
| 1 | SPST toggle switch | Panel mount | SW1 |
| 2 | NC micro limit switch | Lever-type | LS1, LS2 |
| 1 | 100µF 25V electrolytic cap | (optional) | C1 |
| 1 | 100nF ceramic cap | (optional) | C2 |

**Total unique components: 16 types, 28 pieces**

---

## 6. PCB Design Notes

### Board Size Estimate
~60mm × 40mm (2.4" × 1.6") — the DPDT relay is the largest component.

### Layer Suggestion
**2-layer PCB** is sufficient. All through-hole components.

### Layout Guidelines
1. **Power traces** (12V, GND, motor path): **1.0mm minimum** width (handles ~1.5A)
2. **Signal traces** (base resistors, sense): 0.25mm–0.5mm is fine
3. **Ground plane** on bottom layer recommended
4. Place **D5 (flyback)** physically adjacent to K1 relay coil pins
5. Place **D1 next to J3** (LS1 terminal) and **D2 next to J4** (LS2 terminal)
6. Keep **Q1, Q2, R4, R5, R6** grouped together as the AND gate block
7. Add **silkscreen labels** for all connectors: "12V IN", "MOTOR", "LS AVANT", "LS ARRIERE"

### Mounting
- 4× M3 mounting holes at corners
- Consider standoffs for panel mounting

---

## 7. Testing Procedure (after assembly)

1. **Power test:** Apply 12V → LED1 (green) should light. Measure VCC rail = 12V.
2. **Relay test:** Close SW1 → hear relay click, open → click back.
3. **Motor test with both LS closed (jumper J3/J4):** Motor should run. Toggle SW1 → motor reverses.
4. **LS1 test:** Open LS1 connection → motor stops (forward). Close SW1 (reverse) → motor runs (D1 bypass).
5. **LS2 test:** Open LS2 connection → motor stops (reverse). Open SW1 (forward) → motor runs (D2 bypass).
6. **AND gate test:** Open both LS1 and LS2 → LED2 (red) lights up. Measure TP1 ≈ 0V.
7. **Single LS open:** Only one open → LED2 stays off. Measure TP1 ≈ 12V.
