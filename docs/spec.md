# TOTPTools — Pocket TOTP Hardware Token — Specification

Status: Draft (Phase 0 locked, limited build authorized)
Project root: `C:\Users\Alex\Documents\TOTPTools`

## 1. Overview

A pocket-sized hardware authenticator. A button press wakes the device, it computes a
time-based one-time password (TOTP, RFC 6238 — HOTP RFC 4226, 30 s step, SHA-1 by
default) from a stored seed, shows the code on a display, then returns to deep sleep.

A companion app provisions seeds and corrects the clock over BLE.

This is a **security device**: the two decisions that drive the whole design are how
seeds are stored and how accurate time is obtained.

## 2. Goals / Non-Goals

Goals
- Generate correct TOTP codes with no network dependency.
- Hold a few dozen accounts (target ~20), selectable and paged on the display.
- Provision seeds and sync time via BLE from a phone.
- Survive months of standby on a small LiPo.

Non-Goals (for now)
- Wi-Fi provisioning, cloud sync, or OTA.
- A screen-driven GUI or menu system.
- Password storage beyond TOTP seeds.

## 3. Locked Decisions

| Area | Decision | Rationale |
|---|---|---|
| MCU | **ESP32-C3** | BLE 5.0; native secure boot + flash encryption; lowest deep-sleep of the ESP32 family (~5 µA); stays in the ESP-IDF/Arduino ecosystem; cheap. Single-core RISC-V @160 MHz is ample for HMAC-SHA1 + an eInk frame. |
| Display | **3.7" eInk, 480x280** | Upgraded from 1.54" (see §10 Change Log) to show several accounts per page (~10 rows → a ~20-account list in 2 pages). Bistable — codes stay visible at zero power; readable in sunlight. Trade-off: ~5× the panel area means more refresh energy per draw, and partial-refresh complexity. |
| Time source | **Hybrid: DS3231 RTC + BLE correction** | DS3231 (TCXO, ~±2 ppm, ~±1 min/year) is the accurate base and works with no phone; BLE corrects residual drift. |
| Security | **Flash encryption + secure boot** | Minimum sensible bar: seeds are not readable from flash, boot chain is verified. |
| Power | LiPo + charger + regulator, deep sleep on timeout, button wake via RTC GPIO | Quiescent draw (MCU + display) dominates battery life more than battery size. |
| Input | **3 buttons (prev / next / select)** | Navigates the paginated account list; all three are RTC-GPIO wake sources. A rotary encoder was rejected — it cannot cleanly wake the MCU from deep sleep. |

## 4. Open Questions

- Target battery life and physical size (mm) — to be set before enclosure work.
- Seed format to import (otpauth:// URI vs. raw base32 vs. QR).
- BLE pairing/authentication model — how the phone proves it may write seeds.
- Whether to add an ATECC608A secure element later (key never leaves the chip).
- Whether an always-on low-power indicator is needed.

## 5. Architecture (sketch)

- **TOTP core**: HMAC-SHA1 via mbedTLS (bundled with ESP-IDF) over the moving counter
  `floor(unix_time / 30)`; Base32-decode stored seeds; truncate per RFC 4226.
- **Storage**: seeds in encrypted NVS / flash partition; never logged.
- **Time**: DS3231 over I2C is the source of truth; BLE writes an offset correction.
- **Display**: eInk over SPI (480x280); renders a paginated list of accounts
  (~10 rows/page, account name + live code) on wake, then holds the static frame.
- **Input**: three buttons (prev / next / select); any press wakes from deep sleep via
  RTC GPIO.
- **BLE**: custom GATT service for (a) time sync, (b) seed provisioning.

## 6. Phased Plan (with gates)

Every phase ends at a **decision gate** — evidence required before moving on.

### Phase 0 — Decisions (DONE)
Lock time source, MCU, display, security, power, form factor. → this document.

### Phase 1 — Vertical slice (breadboard / dev board)
Spine end-to-end, no app, no BLE:
- Implement TOTP with HMAC-SHA1; validate against the RFC 6238 test vectors.
- Button → generate → render on display → deep sleep.
- **Gate:** output matches reference vectors across multiple step windows
  (evidence = actual vector outputs, not assertions).

### Phase 2 — Time + provisioning
- Add DS3231; verify drift and correction.
- BLE GATT: push a base32 seed + set time.
- Verify the same seed yields the same code as a phone authenticator app.
- **Gate:** hardware code == reference app code for the same seed and time.

### Phase 3 — Security hardening
- Enable flash encryption + secure boot (or introduce ATECC608A).
- Ensure seeds are never logged; define a wipe/tamper path (e.g. long-press).
- **Gate:** seeds not recoverable from flash dump; boot fails on tampered image.

### Phase 4 — Enclosure (OpenSCAD)
- Parametric case: board mounts, display window, button, USB-C charge port,
  battery bay, lanyard loop.
- **Gate:** parts fit the actual boards (measured, not assumed).

### Phase 5 — Companion app
- Minimal BLE provisioning flow (time sync + seed import).
- **Gate:** provision N seeds from a phone and reproduce their codes on-device.
- Note: mobile Web Bluetooth support is limited; a native wrapper may be required.

## 7. Risks

| Risk | Impact | Mitigation |
|---|---|---|
| Time drift corrupts codes | Wrong codes | DS3231 base + BLE correction; resync prompt |
| Seed storage compromise | All accounts leak | Flash encryption / secure boot; never log seeds |
| eInk partial-refresh bring-up | Schedule slip | Prototype on OLED first if needed; keep eInk for final |
| Mobile Web Bluetooth limits | App rework | Plan for a native BLE-capable wrapper |
| Deep-sleep leakage | Poor battery life | Measure quiescent current early; tune peripherals/pull-ups |

## 8. Preliminary BOM (draft)

- ESP32-C3 dev board (Phase 1) → ESP32-C3 module/MCU (Phase 4)
- 3.7" 480x280 eInk module (SPI)
- DS3231 RTC module + CR2032 backup cell
- LiPo cell (~500 mAh class), charger IC (e.g. TP4056 class), LDO/regulator
- 3 tactile buttons (prev / next / select), passives, USB-C receptacle, PCB

Exact part numbers to be confirmed at Phase 1/4 with measured dimensions.

## 9. Repository Layout

```
TOTPTools/
├─ docs/        spec, decisions, test vectors
├─ firmware/    ESP32-C3 firmware (ESP-IDF)
├─ hardware/    OpenSCAD enclosure + board/part notes
└─ app/         BLE companion app
```

## 10. Change Log

- Initial draft — Phase 0 decisions locked (ESP32-C3 · 1.54" eInk · DS3231 RTC + BLE
  hybrid · flash encryption + secure boot).
- Display decision revised: **1.54" 200x200 → 3.7" 480x280 eInk**, to show several
  accounts per page (~20 accounts in 2 pages instead of one code at a time). Ripple:
  higher refresh energy (larger panel area), larger enclosure, and a selection input
  beyond a single button.
- Input decision: **3 buttons (prev / next / select)** for list navigation across pages.
  A rotary encoder was rejected because it cannot cleanly wake the MCU from deep sleep.
