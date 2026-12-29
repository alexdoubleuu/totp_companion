# TOTPTools — Bill of Materials (draft)

Status: draft for **Phase 1–2 prototyping**. Example part numbers are current common
parts; exact choices to be re-confirmed against measurements at Phase 4. This is the
buyable companion to the summary table in [spec.md](spec.md) §8.

Prices are omitted deliberately — they vary a lot by vendor/region and change often.

---

## Phase 1 — vertical slice (dev board + breadboard)

> The host TOTP test (already passing) needs **nothing physical** — only a host C compiler.
> The items below are for the on-device step (button/wake/render/sleep).

| Item | Chosen / example part | Qty | Purpose & notes |
|---|---|---|---|
| ESP32-C3 dev board | **USB-C** board, e.g. **Seeed XIAO ESP32C3** (well-documented, small) or **ESP32-C3 SuperMini** (cheap) | 1 | USB-C as requested. These use the chip's native USB; read note 2 for the one dev-time quirk and its workaround. |
| 3.7" eInk module | **Waveshare 3.7inch e-Paper Module** (B/W, 480×280, SPI) | 1 | Upgraded from 1.54" so several accounts fit per page (~10 rows). Pick the **black/white** variant — 3-colour (B/G) variants refresh much slower. Confirm the controller on the module you buy; it sets the init sequence. |
| Breadboard | half-size, 400 tie-points | 1 | |
| Jumper wires | M–M DuPont | 1 set | |
| USB-C cable | USB-C **data** cable (not charge-only) | 1 | power + flash + `monitor` |

---

## Phase 2 — time + provisioning

| Item | Chosen / example part | Qty | Purpose & notes |
|---|---|---|---|
| RTC module | **DS3231 + AT24C32** breakout ("ZS-042" style), I²C `0x68` | 1 | Time base. **Read note 1 before using a CR2032.** |
| Backup cell | CR2032 (non-rechargeable) — see note 1 — **or** LIR2032 | 1 | Keeps RTC running with main power off. |
| I²C pull-ups | 4.7 kΩ | 2 | Most modules include these; add only if missing. |

---

## Power (phases 1–4)

| Item | Chosen / example part | Qty | Purpose & notes |
|---|---|---|---|
| LiPo cell | 3.7 V single-cell pouch, **~400–600 mAh** (e.g. 602535 / 603040) | 2 | Capacity/size tied to the (open) physical-size decision. Spare for bench. |
| Charger | **TP4056** module with DW01 protection | 1 | Charge LiPo from USB. |
| USB-C receptacle | USB-C female breakout, or a TP4056 module that already has USB-C | 1 | Charge port (spec target). |
| 3.3 V LDO | **HT7333-A** (I<sub>q</sub> ≈ 3.5 µA) or **MCP1700-3302E** (I<sub>q</sub> ≈ 1.6 µA) | 2 | **Low quiescent current is critical.** Do **not** use AMS1117 for the final build (see note 3). |
| Decoupling caps | 1 µF & 10 µF ceramic, 100 nF | set | Per LDO datasheet (input/output). |
| Load switch (optional) | P-MOSFET or load-switch IC | 1 | Cut the eInk + RTC rail during deep sleep to trim standby current. |

---

## Mechanical / UI (phases 1–4)

| Item | Chosen / example part | Qty | Purpose & notes |
|---|---|---|---|
| Tactile buttons | 6×6 mm tactile (or low-profile) | 3 | Direction nav for the account list: **prev / next / select**. All three are RTC-GPIO wake sources (spec §3 input decision). |
| Pin headers | 2.54 mm male/female | set | Breakout + board-to-board. |
| Custom PCB | — | 1 | Phase 4. |
| Enclosure | — | 1 | Phase 4, OpenSCAD in `hardware/`. |

---

## Tools (for bring-up / power measurement)

| Item | Notes |
|---|---|
| Multimeter with **µA DC** range | Required to measure quiescent current early — the top risk in spec §7. |
| Soldering iron + solder + flux | |
| USB-C/micro breakout + leads | |

---

## Notes & gotchas

1. **DS3231 backup cell safety.** Many cheap "ZS-042" DS3231 modules include a
   trickle-charge circuit meant for a **rechargeable LIR2032**, yet ship with a
   **non-rechargeable CR2032**. Continuously trickle-charging a CR2032 is a documented
   leak/swell hazard. Either fit an **LIR2032**, or **remove the charging resistor**
   (commonly labelled 200/201) when using a CR2032.
2. **USB-C boards use the C3's native USB-Serial-JTAG — one dev-time quirk, not a blocker.**
   On these boards the USB device disappears from the host when the chip enters **deep
   sleep** (or if GPIO18/19 are repurposed). In practice: the serial console stops while
   asleep, and to re-flash you **hold BOOT and tap RESET** to enter download mode (esptool
   usually triggers this automatically on connect). That's an inconvenience during
   bring-up only — the firmware can simply avoid sleeping immediately while we develop,
   and deep sleep is exactly what the finished product should do. The final custom PCB
   will have its own USB-C port regardless (charge + data). If you want a totally
   frictionless console *and* USB-C, pick a board that carries a separate USB-UART bridge
   (CH340/CP2102) next to the USB-C socket.
3. **Regulator quiescent current.** The MCU's deep-sleep draw is only a few µA, so a
   100 µA-class LDO (e.g. RT9193, most AMS1117 boards) would *dominate* the standby
   budget. HT7333-A (~3.5 µA) or MCP1700 (~1.6 µA) keep it sane. Note the MCP1700's
   I<sub>q</sub> rises in dropout near end-of-battery.
4. **eInk behaviour.** Bistable → codes stay visible at zero power (a core reason for
   the display choice). The 3.7" 480×280 panel drives over 4-wire SPI (mode 0); BS1
   selects 3-/4-wire. Its larger area (~5× the 1.54" panel) costs more energy per full
   refresh — design for on-demand renders, not continuous refresh.
5. **Secure element (ATECC608A)** — optional, tracked in spec §4. Do not buy until/unless
   we decide to add it.

---

## Open questions that would change this BOM

- **Physical size** → drives LiPo cell size, PCB outline, enclosure.
- **Number of accounts + selection UI** → number and type of buttons.
- **Seed import format** (otpauth:// vs raw base32 vs QR) → mostly affects the app, little BOM impact.
- **BLE pairing/authentication model** → no BOM impact yet.
- **Whether to add an ATECC608A** → adds one part now.
