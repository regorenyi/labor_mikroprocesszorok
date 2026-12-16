# Pong Project — Hardware Build Guide

This guide describes how to physically assemble the two-board Pong system on
**2 × NUCLEO-F446ZE** boards. Both boards are wired **identically**; the only
difference between them is a compile-time role setting (`PONG_NODE_ROLE`,
see the CubeMX/CubeIDE tutorial).

The two photos in `docs/` (`nucleo_f446ze_zio_left.jpg`, `nucleo_f446ze_zio_right.jpg`)
show the ZIO headers (CN8, CN9, CN10) of the Nucleo-F446ZE and the alternate
function of every pin. Use them to locate the pins listed below.

---

## 1. Bill of Materials (per board, all items ×2)

| Qty | Item | Purpose |
|-----|------|---------|
| 1 | NUCLEO-F446ZE board | Game node (master or slave) |
| 1 | 0.96" OLED display, SSD1306 controller, **I2C**, 128×64, I2C address **0x3C** | Renders its half of the court |
| 1 | 10 kΩ linear potentiometer | Player paddle control |
| 1 | Breadboard (min. ~30 rows) | Mounting the pot / connections |
| ~10 | Dupont jumper wires (female–male for the ZIO headers) | Wiring |
| 2 | Micro-USB cable | Power + flashing via the onboard ST-LINK |

Optional (only if you want the extra HMI hardware the generated code defines,
the Pong game itself does not use them):

| Qty | Item | Purpose |
|-----|------|---------|
| 5 | Push buttons | HMI_BTN1..5 on PE5, PE3, PE2, PE4, PE6 |
| 4 | LED + 330 Ω resistors | HMI_LED_1..4 on PD7, PD6, PD5, PD4 |

---

## 2. Pin usage summary (identical on both boards)

| Signal | MCU pin | Nucleo header location | Direction | Connected to |
|--------|---------|------------------------|-----------|--------------|
| I2C2_SCL | **PF1** | CN9, left column (marked `I2C2_SCL`) | Output | OLED SCL |
| I2C2_SDA | **PF0** | CN9, left column (marked `I2C2_SDA`) | Bidirectional | OLED SDA |
| ADC1_IN10 (pot) | **PC0** | CN9, left column (marked `A1` / `ADC1_IN10`) | Analog in | Pot wiper |
| USART6_TX | **PG14** | CN10, Arduino header **D1** | Output | Other board's RX |
| USART6_RX | **PG9** | CN10, Arduino header **D0** | Input | Other board's TX |
| OLED supply | 3V3 | CN8, top (`3V3`) | — | OLED VCC, pot end |
| Ground | GND | CN8 (`GND`) | — | OLED GND, pot end, other board GND |
| (onboard) LD1 | PB0 | Onboard green LED | Output | Role indicator: ON = master |
| (onboard) LD2 | PB7 | Onboard blue LED | Output | ON = UART link healthy |
| (onboard) LD3 | PB14 | Onboard red LED | Output | ON = game over state |

Notes:

- All three onboard LEDs (LD1/LD2/LD3) are already on the Nucleo board —
  no external wiring needed.
- The five HMI buttons (PE2–PE6) and four HMI LEDs (PD4–PD7) are configured
  by the generated GPIO code but are **not used by the Pong game logic**.
  Wire them only if you plan to extend the project.
- The button pins are configured **without internal pull resistors**, so if
  you do wire buttons, connect them between the pin and **GND** and add an
  external **10 kΩ pull-up from the pin to 3V3** on each button.

---

## 3. Wiring steps (repeat for each board)

### Step 1 — OLED display (I2C2)

The code talks to a single SSD1306 at I2C address 0x3C on I2C2 at 400 kHz.

| OLED pin | Connect to Nucleo |
|----------|-------------------|
| VCC | `3V3` (CN8, top of the ZIO header) |
| GND | `GND` (CN8) |
| SCL | `PF1` (CN9, left column — `I2C2_SCL`) |
| SDA | `PF0` (CN9, left column — `I2C2_SDA`) |

- Typical 0.96" modules have 4.7 kΩ pull-ups on SDA/SCL onboard, which is
  enough at 400 kHz for the short wires used here. If the display does not
  respond, add two external 4.7 kΩ pull-ups from SDA and SCL to 3V3.
- Check the module's I2C address: most 0.96" SSD1306 modules are 0x3C
  (silk-screen often says `0x78`, which is 0x3C in 7-bit form). This matches
  `OLED_I2C_ADDR (0x3C << 1)` in `src/Core/Inc/OLED_conf.h`.

### Step 2 — Player potentiometer (ADC1_IN10)

| Pot pin | Connect to Nucleo |
|---------|-------------------|
| End 1 | `3V3` (CN8) |
| End 2 | `GND` (CN8) |
| Wiper (middle) | `PC0` (CN9, left column, marked `A1` / `ADC1_IN10`) |

Use a **10 kΩ linear** pot. Turning it towards the 3V3 end moves the paddle
towards the bottom of the screen (per `AdcPot_GetPaddleY()` mapping). If the
paddle moves the wrong way for your taste, swap the two ends.

### Step 3 — Inter-board UART link (USART6, 115200 baud)

The two boards exchange game state and paddle positions over a plain 3-wire
UART connection. **TX and RX are cross-connected**:

```
MASTER (left board)                 SLAVE (right board)
PG14  (D1, TX)  ------------------> PG9  (D0, RX)
PG9   (D0, RX)  <------------------ PG14 (D1, TX)
GND             ------------------  GND
```

- PG14 = Arduino header **D1**, PG9 = Arduino header **D0**, both on **CN10**
  (see the right-hand photo: `PG_14` next to the D1 label, `PG_9` next to D0).
- Both boards run on 3.3 V logic, so **no level shifter is needed**.
- The shared GND wire is mandatory — without it the link will be unreliable
  even though both boards are powered from USB.
- Do **not** connect 5V/VIN between the boards; USB power on each board is
  enough.

### Step 4 — (Optional) buttons and extra LEDs

Buttons: PE2, PE3, PE4, PE5, PE6 (CN9, right column for PE4/PE5/PE6, and PE2
/PE3 nearby on the ZIO header) → each pin to one side of a push button, other
side of the button to GND, plus a 10 kΩ pull-up from the pin to 3V3.
(Technically `USER_Btn` PC13 is the blue user button on the Nucleo itself —
no wiring needed.)

Extra LEDs: PD7, PD6, PD5, PD4 (CN9, right column) → each pin through a
330 Ω resistor to an LED, LED cathode to GND.

---

## 4. Powering the system

- Plug each board into its own USB port (PC, hub, or charger). The onboard
  ST-LINK powers the MCU through the USB connection.
- Both boards may also be powered from one USB power bank / charger via a
  dual-headed cable, as long as the inter-board GND wire is connected.
- No external 5 V supply is required: the OLED (3V3, ~20 mA) and the pot draw
  negligible current.

---

## 5. Final assembly layout

```
        +---------------------+            +---------------------+
        |  MASTER Nucleo      |            |  SLAVE Nucleo       |
        |  (left player)      |            |  (right player)     |
        |                     |            |                     |
        | PF0/PF1  --- OLED L |            | PF0/PF1  --- OLED R |
        | PC0      --- POT L  |            | PC0      --- POT R  |
        | PG14(TX) ---------- |--------- > | PG9 (RX)            |
        | PG9 (RX) <--------- |---------- | PG14(TX)            |
        | GND      ---------- |---------- | GND                 |
        +---------------------+            +---------------------+
             USB (power/flash)                  USB (power/flash)
```

Place the two OLEDs edge to edge: the **master renders the left half of the
court, the slave renders the right half** (per `app_config.h`).

---

## 6. Pre-power-on checklist

- [ ] OLED VCC on **3V3**, not 5V (5 V can damage a non-tolerant module; most
      modules accept it, but 3V3 is the safe choice)
- [ ] OLED SCL → PF1, SDA → PF0 (not swapped)
- [ ] Pot wiper → PC0; ends to 3V3 and GND
- [ ] UART crossed: master TX (PG14/D1) → slave RX (PG9/D0) and vice versa
- [ ] **GND wire between the two boards present**
- [ ] OLED I2C address is 0x3C

## 7. First power-on: what the LEDs tell you

| LED | Meaning |
|-----|---------|
| LD1 (green) solid ON | This board runs as **master** |
| LD2 (blue) ON | UART link to the other board is alive (packets arriving) |
| LD2 (blue) OFF | No valid packets for > 500 ms — check wiring/roles |
| LD3 (red) ON | Game over state (someone reached 5 points) |

## 8. Troubleshooting

| Symptom | Likely cause / fix |
|---------|--------------------|
| OLED stays blank | Wrong I2C address (0x3C vs 0x3D), SDA/SCL swapped, missing pull-ups, VCC not 3V3 |
| OLED blank and LD2 (blue) never lights on that board | The I2C transfer in `OLED_Init()` blocks forever (`HAL_MAX_DELAY` in `OLED.c`) — the bus is stuck on that board: loose SDA/SCL wire, short, or SDA/SCL swapped. Check that OLED's wiring first; swap the two OLED modules between boards to isolate |
| OLED blank but LD2 (blue) lights | Firmware runs and draws — the module itself is not answering: wrong I2C address variant (0x3D), SH1106 controller instead of SSD1306, or a defective module |
| OLED shows garbage/offset picture | Wrong display controller (SH1106 instead of SSD1306) — the driver in `OLED.c` targets SSD1306 |
| LD2 (blue) never lights | UART wires not crossed (TX→TX), missing common GND, or both boards compiled with the same role |
| Ball freezes, other half of court static | Link timeout — slave stops receiving state; check TX/RX and baud (115200) |
| Paddle jumps or is noisy | Pot end pins floating — ensure both ends are firmly on 3V3/GND; use a 10 kΩ pot |
| Paddle moves opposite to expectation | Swap the two outer pins of the potentiometer |
