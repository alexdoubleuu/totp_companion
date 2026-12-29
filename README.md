# TOTPTools

A pocket-sized hardware TOTP authenticator. Press a button, the device wakes, computes
a time-based one-time password from a stored seed, shows it on an eInk display, then
goes back to sleep. A companion app provisions seeds and corrects the clock over BLE.

No network required to generate codes. Seeds are stored encrypted and never logged.

The full specification lives in [docs/spec.md](docs/spec.md); parts are tracked in
[docs/bom.md](docs/bom.md).

## Status

**Phase 1 (vertical slice) — in progress.**

| Item | State |
|---|---|
| TOTP core (HOTP RFC 4226 + TOTP RFC 6238, SHA-1, 30 s step, Base32) | Done |
| Host test vs. official RFC vectors | Done — 41/41 pass |
| On-chip self-test through the device crypto path | Done — 16/16 pass |
| Firmware builds and flashes on ESP32-C3 | Done |
| Button → wake → compute → render on eInk → deep sleep | Pending display + button hardware |

## Locked hardware decisions

See [spec.md §3](docs/spec.md) for rationale.

| Area | Decision |
|---|---|
| MCU | ESP32-C3 (ESP-IDF, BLE 5.0, secure boot + flash encryption, ~5 µA deep sleep) |
| Display | 3.7" eInk, 480×280, SPI (bistable — codes stay visible at zero power; paginated multi-account list) |
| Time source | DS3231 RTC (I²C) as base, corrected over BLE |
| Power | LiPo + charger + low-quiescent LDO, deep sleep on timeout, button wake |
| Security | Flash encryption + secure boot; seeds encrypted, never logged |
| Input | 3 buttons (prev / next / select) — list navigation; all wake from deep sleep |

## Repository layout

```
TOTPTools/
├─ docs/        spec, BOM, decisions, test vectors
├─ firmware/    ESP32-C3 firmware (ESP-IDF) + host test harness
├─ hardware/    OpenSCAD enclosure + board/part notes
└─ app/         BLE companion app
```

## Firmware

The TOTP logic is platform-independent: [totp.c](firmware/components/totp/totp.c) never
talks to a crypto library directly. It calls a single hook,
`totp_hmac_sha1()`, declared in
[hmac_sha1.h](firmware/components/totp/hmac_sha1.h). Each platform supplies its own
implementation:

- **host** — [hmac_sha1_host.c](firmware/host/hmac_sha1_host.c): portable, self-contained.
- **device** — [hmac_sha1_mbedtls.c](firmware/components/totp/hmac_sha1_mbedtls.c):
  a thin wrapper over the Mbed TLS / TF-PSA-Crypto PSA MAC API
  (`psa_mac_compute` with `PSA_ALG_HMAC(PSA_ALG_SHA_1)`).

This keeps byte-for-byte identical TOTP behaviour on host and chip, and is why the same
test vectors are run in both places.

Public API ([totp.h](firmware/components/totp/totp.h)):

- `base32_decode()` — RFC 4648 Base32 decode.
- `hotp_sha1()` — RFC 4226 HOTP.
- `totp_sha1()` — RFC 6238 TOTP over the moving counter `floor(unix_time / 30)`.

## Build & test

### Host test (no hardware needed)

Compiles the TOTP core against the portable SHA-1 and checks the official RFC 4226
Appendix D and RFC 6238 Appendix B vectors.

```
powershell -ExecutionPolicy Bypass -File firmware/host/run_tests.ps1
```

Exit code `0` means every vector passed. The script uses the QMK-bundled MSYS2 `gcc`
by default; edit `$gccBin` at the top of
[run_tests.ps1](firmware/host/run_tests.ps1) to point at any host C compiler.

### Device firmware (ESP-IDF)

Requires ESP-IDF (developed against **v6.1.1**) with the `esp32c3` target.

```
cd firmware
idf.py set-target esp32c3
idf.py build
idf.py -p <PORT> flash monitor
```

`app_main()` in [main.c](firmware/main/main.c) runs the same RFC vectors through the
on-chip crypto path and prints expected vs. actual over the serial console, so the
device self-test can be checked without any display or button attached.

## Roadmap

| Phase | Goal |
|---|---|
| 1 — Vertical slice | TOTP core + button → render → deep sleep (breadboard / dev board) |
| 2 — Time + provisioning | DS3231 time base; BLE GATT to push a seed and set the clock |
| 3 — Security hardening | Flash encryption + secure boot; seed wipe path |
| 4 — Enclosure | Parametric OpenSCAD case, fitted to measured parts |
| 5 — Companion app | Minimal BLE provisioning flow (time sync + seed import) |

Every phase ends at a decision gate — evidence required before moving on (see
[spec.md §6](docs/spec.md)).

## Security notes

- This is a security device: the two design drivers are how seeds are stored and how
  accurate time is obtained.
- Seeds are intended to live in encrypted flash and must never be written to logs.
- Flash encryption + secure boot are the minimum bar and land in Phase 3.
