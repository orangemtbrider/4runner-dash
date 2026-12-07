# Stress test of the Hakari Gauge firmware, December 2026

Tested: `main` at merge 7620048 (vehicle profiles, units, fuel economy, Toyota CAN trans temp), on branch `stress-tests`.

**How:** a new harness (`tools/stress/`, see its README) runs the firmware's real `setup()` and `loop()` on a Mac against fakes for everything outside the board:
- a fake truck and a fake ELM327 adapter, whose replies are parsed by the real ELMduino 3.4.1 library
- fake Bluetooth, a fake touch screen and fake flash storage that counts writes
- a simulated clock

It is built with AddressSanitizer and UndefinedBehaviorSanitizer, so any memory error or undefined arithmetic stops the run at the faulty line. Every scenario ran on all 7 vehicle profiles.

**Scale:** about 2,630 simulated hours across the suite, about 109 days in total:
- 734 million passes of `loop()` and 11.8 million adapter commands
- 4 million fuzzed loops per profile
- 1,000 connection faults per profile
- one continuous 52-day run on the default profile that crosses the 49.7-day `millis()` wrap

**Rerun:** `tools/stress/run_all.sh` (about an hour) or `tools/stress/run_all.sh quick` (about 10 minutes).

## Summary

| # | Severity | Finding | Fix size |
|---|---|---|---|
| E1 | **High** · fixed | ELMduino crashes the board on one kind of malformed reply. The board reboots, and a stuck adapter could reboot it on every poll | Small (2 lines in a library copy) |
| M1 | Medium · fixed | With the key off and the dash still powered, it polls forever. On CAN trucks that's about 9 requests a second all night, and the screen shows a red "ECU NOT RESPONDING" | Medium |
| M2 | Medium · fixed | A trans temp swinging more than 2 °C around a limit chirps every few seconds (132 to 368 chirps in 30 minutes) | Small |
| L1 | Low · fixed | Flash is written about once a second while stopped with hot trans fluid (about 2,100 to 2,400 writes per hour in stop-and-go) | Small |
| L2 | Low | The trend estimate can show "105° in ~N min" on flat but very noisy readings | Small |
| L3 | Low | Nonsense saved values (from a bug or a downgrade) are used as-is: no crash, but silly numbers | Small |
| L4 | Low | During CODES > READ with the key off, the screen freezes and ignores taps for up to about 30 s | Medium |
| L5 | Low | The converter (T/C) reading is dropped outright when outside −39..150 °C. Trans and coolant instead accept an out-of-range value after two agreeing replies | Small |

Nothing else failed. The rule that the dash only reads held for all 11.8 million commands sent to the adapter.

**What passed:**
- **Read-only rule:** mode 04 was only ever sent after the two-tap confirm.
- **Profiles:**
  - Trucks with no trans temp never asked for it.
  - `21D9` was only sent to CAN GX470 / 4th-gen trucks, with header 7E0.
- **Memory:** no other memory errors, leaks or undefined maths. Live heap after 1 day was 9.5 KB and after 4 days 10.0 KB. After 100 or 400 connection faults it was 6.6 KB either way.
- **Watchdog:** the longest gap between watchdog feeds was 20 s, during a Bluetooth name search. The limit is 90 s.
- **Clock wrap:** every timer works across the 49.7-day `millis()` wrap, both in the targeted `rollover` test and in the 52-day run (1,248 simulated hours, 78 hours of driving, readings live at least 97% of driving time, 13,121 odometer saves). That covers the confirms, the keypad, stale-value expiry, the trend fit, the pending-code check, the heartbeat, rainbow, brightness and heat minutes.
- **Displayed values:** no NaN, infinity or overflowed number ever reached the screen.
- **Recovery:** after every fault the dash came back to live readings, even with the adapter returning garbage 60% of the time.
- **Layout:** extreme values fit on every page in every profile and unit. Examples: 150 °C / 302 °F, −40, 6,999 rpm, 199 km/h, an odometer of 1,000,004 km and 16 stored codes.

---

## E1 (High): ELMduino crashes on a reply ending in a "line:" without a line break

**What happens:** ELMduino's `parseMultiLineResponse()` handles replies that contain a `:`, the form CAN multi-frame answers take (`0:61D9...`, `1:...`). It walks the reply line by line. When the last line has no carriage return before the `>` prompt, the walk hits `if (*(end + 1) == '\0')` with `end == NULL` (`ELMduino.cpp` line 2676 in 3.4.1). That reads memory address 1, which on the ESP32 is a LoadProhibited panic and a reboot.

**Effect in the truck:**
- The dash restarts: a few seconds of boot, then about 20 s to reconnect. Trip max temps, trip fuel economy and the trend are lost.
- If an adapter always formats one reply this way, the dash would reboot on every poll of that reading, which makes it unusable.
- GX470 and 4th-gen trucks are most exposed: their trans temp (`21D9`) is a multi-frame reply on every poll.

**How likely:** a normal ELM327 always ends lines with `\r\r>`. The crash needs bytes lost on the Bluetooth link, a clone adapter with odd formatting, or line noise that adds a `:`. The fuzz test hit it within about 100 simulated seconds at a 60% junk rate. Real rates are far lower, but over months of driving it's a plausible cause of an occasional "Restarted after a freeze".

**Repro:**
```bash
tools/stress/build.sh 4runner_3rdgen_auto
tools/stress/build/stress_4runner_3rdgen_auto elmcrash
```
It sends the reply `0:4105>` to one PID request. UBSan stops at `ELMduino.cpp:2676:19: applying non-zero offset 1 to null pointer`. The test reproduces it on every profile.

**Upstream:** ELMduino's current GitHub master still has the same lines, checked 2026-12-07.

**Recommended fix:** a patched copy of ELMduino inside the sketch (`FourRunnerDash/src/ELMduino/`, which Arduino compiles with the sketch). Change the end of the loop to:
```cpp
if (end == NULL || *(end + 1) == '\0') start = NULL; else start = end + 1;
```
Optionally, also report it upstream; posting an issue needs your OK.

**Test:** `elmcrash` failed before the fix and passes now. The fuzz scenario no longer steers around this trigger.

## M1 (Medium): key off, dash still powered → it keeps working the truck all night

**What happens:** with the key off, the dash stays connected and keeps polling:

| Trucks | Requests per hour, key off |
|---|---|
| K-line ('96–'04 4Runner, Tacoma, LC80) | about 1,550 (each one a 5-baud bus wake-up attempt) |
| CAN (GX470, 4th-gen V8) | about 33,000 (9 a second) |

The status shows a red **ECU NOT RESPONDING** and the backlight stays at full brightness in daylight.

**Effect:** this only matters if the 12 V socket the dash uses stays live with the key off. Check each truck; I couldn't confirm it for any model. If it does stay live:
- CAN requests can keep modules awake and drain the battery over days.
- The adapter can never go to sleep.
- The screen glows red all night.

**Test:** the `parked` scenario prints `parked 4 h, key off: N adapter requests per hour`.

**Recommended fix:**
- After about 60 s with no ECU reply, drop to one probe every 30–60 s.
- Show a neutral "KEY OFF?" in place of red, and dim the screen.
- Resume full polling on the first answer.

In the build guide, tell owners to use a socket that switches off with the key.

## M2 (Medium): chirp spam around a limit

**What happens:** the warning chirp sounds every time the alarm level rises from 0 to 1. The 2 °C hysteresis stops ±1.5 °C flicker: 1 chirp in 30 minutes. A trans temp swinging ±3 °C around 105 °C, though, gave:
- 132 chirps in 30 minutes on K-line trucks
- 368 in 30 minutes on CAN trucks, which poll faster
- 0 on no-trans profiles

Real swings that size happen on rolling hills while towing.

**Test:** `values` prints `chirps with trans at 105 +-3 C for 30 min`.

**Recommended fix:** after a chirp, don't chirp again for 5–10 minutes unless the level reaches critical. The tile colour and LED still show the level the whole time.

## L1 (Low): flash written every second while stopped with hot fluid

**What happens:** `maybeSaveMaint()` saves trans heat minutes whenever the truck is stopped and the count has changed. The count goes up every second the fluid is ≥ 100 °C, so while stopped it saves about once a second:

| One hour of stop-and-go | Flash writes |
|---|---|
| Trans at 104 °C | 2,157 to 2,395 |
| No trans temp | 300 |

Normal driving: about 168 writes per hour, almost all of them the odometer every 500 m.

**Wear estimate:** the flash storage area (NVS) is 5 × 4 KB pages, about 110 entries per page erase, rated about 100,000 erases. That gives roughly 55 million writes. At 2,400 an hour that's about 23,000 hours of hot stop-and-go, so wear isn't a real risk. Each write still takes flash time and adds a little power-cut exposure for nothing.

**Test:** `values` prints `flash writes in 1 h of stop-and-go`.

**Fix:** on a stop, save heat only if 30 s or more is unsaved, or once per stop.

## L2 (Low): trend estimate fooled by very noisy readings

**What happens:** with trans readings jumping ±4 °C at random around a steady 95 °C, the 90-second slope fit once crossed 0.5 °C/min and showed "105° in ~N min". Flat and steadily falling temps never did. Real B4 / 21D9 readings move in 1 °C steps and change slowly, so this is unlikely in a truck.

**Test:** the `values` check "trend: no 'C in ~N min' on flat, noisy or falling temps" is marked KNOWN.

**Fix if wanted:** require the fit's residual to be small, or the rise to hold for two consecutive fits.

## L3 (Low): nonsense saved values are used as-is

**What happens:** start-up with corrupt or wrong-type saved values never crashed. Missing, wrong-type and wrong-length values fall back to defaults. In-range-type nonsense is used as-is, for example `oilAtM = 4,294,967,294` m or `heatS = 4,294,967,295`, and the MAINT page then shows a last oil change of 4.29 million km.

**Test:** `nvs --case 1..7`.

**Fix:** on load, reset an odometer, oil or heat value that's out of range: above 2,000,000 km, or a last oil change after the odometer.

## L4 (Low): READ with the key off freezes the screen

**What happens:**
- CODES > READ and the background pending-code check use blocking commands, each with a 4 s timeout.
- READ is 03, 07 and up to 6 freeze-frame queries. With the key off it can hold the screen for about 30 s, and taps in that time are lost.
- The watchdog is fed between commands, so this never comes close to its limit.

**Fix:** only if it bothers you in use. Make READ non-blocking, like the PID polling.

## L5 (Low): converter temp has a hard range

**What happens:** T/C readings outside −39..150 °C are dropped outright, with no "believe it after two agreeing replies" step like trans and coolant get. A converter at exactly −39 °C (a cold-soaked truck) shows `--`. 150 °C is above any real converter temp, so this is cosmetic.

---

## Checked in other ways

- **Stack:** compiled for the ESP32 with `-fstack-usage` (GX470 profile, boot animation on). The largest frames are:

  | Function | Stack (bytes) |
  |---|---|
  | `addTransSample` | 432 |
  | `bootAnimation` | 400 |
  | `drawInfoPage` | 320 |
  | ELMduino `parseMultiLineResponse` | 320, plus a 256-byte buffer sized at run time for the GX/4th-gen payload |
  | `readCodeList` | 304 |

  The deepest call chain (loop → read codes → blocking command → multi-line parse) comes to roughly 1.5–2 KB, against an 8 KB loop stack. To confirm on the board, print `uxTaskGetStackHighWaterMark(NULL)` once a minute for a drive.
- **Heap fragmentation:** about 2.3 million small `String` allocations per hour of driving, but no growth. The ESP32's allocator handles this pattern well. Real fragmentation can only be measured on the board: log `ESP.getMaxAllocHeap()` with the heartbeat for a few days.
- **Flash wear, normal use:** about 168 writes per driving hour. At 400 hours a year that's about 67,000 writes a year against a budget of about 55 million.
- **Power cut mid-write:** ESP-IDF's NVS writes are atomic by design, so a cut loses at most the latest value. The harness tested what the firmware does with missing or odd values (L3), not the flash chip itself.

## What emulation can't test

- **Real Bluetooth:** connect times, link drops and how often bytes are lost. That loss rate decides how often E1 can happen.
- **Real adapters:** clone ELM327 quirks, VP11 sleep behaviour, and how an OBDLink formats multi-frame replies.
- **Real trucks:**
  - K-line timing and real ECU replies
  - whether 21D9 matches Techstream
  - whether each truck's 12 V socket is switched (M1)
- **Heat:** a CYD in a closed cab in summer. The ESP32 is rated to 85 °C, and the LCD and resistive touch drift when hot. Check that the dash still boots and reads touch after a day parked in the sun.
- **Power:** brownouts while cranking. A reboot on every start would show as "Restarted after a freeze" or a blank screen.
- **Display and touch hardware:** ghost touches from a noisy supply, real SPI timing and real light-sensor readings.
- **Long-run board behaviour:** real heap fragmentation and the real stack high-water mark. Both can be logged on the board as described above.

## Fixes made in this branch

The findings above describe the firmware as it was (main at 7620048). On 2026-12-07 Alex approved fixing E1, M1, M2 and L1. L2 to L5 are unchanged.

| # | Fix | Regression test (all 7 profiles pass) |
|---|---|---|
| E1 | A copy of ELMduino 3.4.1 (MIT, licence kept) in `FourRunnerDash/src/ELMduino/`, included as `"src/ELMduino/ELMduino.h"`. Two fixes in `parseMultiLineResponse()`, marked `HAKARI PATCH`: the null-pointer read, and a second bug the test then found. A 256-character line wrote one byte past its buffer (`PAYLOAD_LEN` is 256 on the GX470 and 4th-gen V8). Owners no longer install ELMduino separately | `elmcrash` sends the crashing reply, a variant of it, and a 256-character line, then requires live readings again. The unpatched library fails at `ELMduino.cpp:2676`; with only the first fix it fails with "index 256 out of bounds" |
| M1 | After `KEYOFF_AFTER_S` (60 s) with no ECU answer **and** the battery below 13.2 V, the dash goes quiet. Every 15 s it alternates an ECU probe (coolant) with a battery read from the adapter (ATRV, which never touches the truck's bus). Other effects: a grey `KEY OFF?` status, the backlight capped at `BRIGHT_KEYOFF` (15), the LED off, and background code jobs wait. READ/CLEAR still run. Any ECU answer, or 13.2 V or more, restores full polling, and a tap probes the ECU at once. An ECU that goes silent with the engine running (13.2 V or more) stays a red `ECU NOT RESPONDING` | `parked` checks: at most 300 requests an hour, `KEY OFF?`, backlight ≤ `BRIGHT_KEYOFF`, LED off and volts still shown. It also checks key-on and tap recovery, that a silent ECU with the engine running stays red, and that an engine started with a silent ECU leaves `KEY OFF?` |
| M2 | After a warning chirp, no more warning chirps for `CHIRP_COOLDOWN_MIN` (5 min). The card colour and LED still follow the level, and critical always beeps. Why 5: it stops chirps every few seconds on rolling hills, while a second climb a few minutes later still gets its own chirp | `values`: at most 30 / 5 + 1 = 7 chirps in 30 min of ±3 °C swings |
| L1 | Heat minutes are saved once per stop plus every 60 s of new heat, not every second while stopped | `values`: at most 800 flash writes in 1 h of stop-and-go |

While writing the M1 test, two problems in the first version of the fix turned up and were fixed:
- A tap made while a key-off probe was still waiting for its reply was lost.
- With no battery reads while quiet, an engine started with a silent ECU stayed grey instead of turning red.

**Results after the fixes** (full `run_all.sh`, 2026-12-07; the run includes the 52-day drive across the `millis()` wrap):

| | Before | After |
|---|---|---|
| Key off, requests per hour | 1,550 (K-line) to 33,000 (CAN) | 240 on every profile (half are adapter-only battery reads); 0 flash writes in 4 h |
| Key on to live readings | — | 1.3–1.7 s (CAN and K-line no-trans profiles), 14.9 s on the two K-line profiles with trans; tap after key-on 1.0–2.6 s |
| Chirps, trans at 105 ±3 °C for 30 min | 132–368 | 0–6 |
| Flash writes, 1 h stop-and-go with hot trans | 2,100–2,400 | 300–598 |
| `elmcrash` | crash | pass |

Totals for the run:
- 747.6 million loop passes, 7.4 million adapter commands, about 2,633 simulated hours.
- 306 checks pass. The only non-pass is the known L2 trend check.
- The read-only rule held for every command.

Fewer commands than the first run, because parked dashes now go quiet.

**Other checks:**
- `tests/run_tests.sh`: 0 failures.
- The simulator's default screens are byte-identical to main 7620048.
- All 7 profiles compile for the board with no errors: about 1.24 MB each (1,236,898–1,240,150 bytes), 39% of Huge APP or 61% of a No FS 2 MB slot, with 62,196 bytes of globals.

**Not done:** nothing has been flashed or tried in a truck. The key-off behaviour, especially the 13.2 V threshold against each truck's resting and charging voltage, should be checked on a real socket that stays live. The fixes haven't been offered upstream to ELMduino.
