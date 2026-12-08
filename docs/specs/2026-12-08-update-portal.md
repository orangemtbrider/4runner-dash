# Spec: key-gated firmware update page (2026-12-08)

Tier: T2 (it serves per-customer firmware, including personal boot-screen text).

## Goal
A buyer can reflash their own dash from a computer in about two minutes. They
use the key on the card in the box, or scan its QR code, and need no account or
app. Each dash gets its own image: profile, boot screen and version.

## Out of scope
Over-the-air updates from the dash itself, phones (no Web Serial for this
board's CH340 chip on iOS or most Android), accounts, payments.

## Design
- **Firmware:** `FW_VERSION` and `UNIT_ID` (set per dash by the release tool).
  The first serial line at power-on is `HAKARI fw=<v> unit=<id> profile=<name>`,
  also sent in reply to `version`. INFO page row: FIRMWARE / UNIT.
- **Key:** 16 Crockford base32 characters: 75 random bits plus a weighted
  mod-31 check character. Reusable, and revocable with `rotate`.
- **Site:** static only (Netlify drag-and-drop). The firmware sits at
  `/u/<sha256("hakari-unit-v1|"+key)[:32]>/` with `manifest.json`. The page
  hashes the key in the browser, so no key is ever on the site or sent to it.
- **Flasher:** Web Serial (Chrome/Edge) plus esptool-js served from the site.
  It writes only bootloader 0x1000, partitions 0x8000, boot_app0 0xE000 and
  app 0x10000, with no full erase. NVS at 0x9000 is kept.

## Threats and what handles them
| Risk | Handling |
|---|---|
| Guessing keys | 75-bit keys; ~10^22 tries per hit. No server, so no lockout is needed |
| Key leaks via server logs, referrers or history | Key travels only after `#` (never sent to any server); the page strips it from the address bar and the current history entry with `history.replaceState`. The browser's global history list may still keep the QR link, so the page tells buyers to keep the key safe, and `rotate` is the fix for a shared computer. `Referrer-Policy: no-referrer`; no analytics on the page |
| Key in the deployed site | `build.py` scans its output for every key in `~/.hakari/units` and deletes the build if one is found |
| Lost or shared card, resold truck | `rotate`: new key, old folder name gone at the next deploy. Netlify keeps old deploys at their own permalink URLs, so after a rotate also delete the older deploys in Netlify (the tool prints this reminder) |
| Netlify account taken over | Whoever controls the account can replace the page and firmware. Turn on two-factor sign-in for the Netlify account |
| Wrong image on the wrong dash | Page reads the dash's `unit=`; a mismatch blocks the flash. No identity line (an interrupted flash, or a dash flashed before this change) needs an explicit tick, which counts for one attempt only. No dashes have shipped without the identity line |
| Tampered or corrupt download | Manifest checked: exactly four distinct parts at the four known offsets, size limits, SHA-256 per file checked before writing. After writing, the chip reports the MD5 of each region and esptool-js compares it with the page's own MD5 |
| Page tries to wipe settings | No erase-all anywhere. Offsets outside the four are refused by the page |
| Third-party script compromise | CSP `script-src 'self'`; esptool-js pinned, reviewed and self-hosted; no CDN |
| Clickjacking | `frame-ancestors 'none'` (site-wide CSP) |
| Search engines or caches keeping unit folders | `/u/` disallowed in robots.txt, `X-Robots-Tag: noindex`, `Cache-Control: no-store`; not in the sitemap |
| Personal data in images | Folder names are hashes; no names in paths or the manifest. Build-machine paths stripped from images (`-ffile-prefix-map`); the build refuses an image containing `/Users/` |
| Keys lost with the Mac | Registry is small: back it up (open item). Worst case: rotate every key and email new cards |
| Keys on an unencrypted drive | Registry lives in `~/.hakari/units` on the FileVault disk, folders 0700 and files 0600. Keys are never printed; `check` reads the key with a hidden prompt; the QR text goes to `qr.swift` on stdin, not the command line |
| Page used twice at once, or a half-finished update | The update freezes the found manifest, blocks a second click and locks the key form until it ends, including when the port picker is cancelled |
| Phishing lookalike page | Card and page both say to use only hakari-gauge.netlify.app/update; Alex never emails another link |
| Read-only OBD rule | The update path never talks to the truck; the new identity line and `version` command only print |

## Acceptance criteria
1. A valid key (typed with dashes, spaces, lower case or O/I/L look-alikes) shows the unit, truck and version. **Checked locally.**
2. A typo shows "doesn't look like a key". A valid but unknown or rotated key shows "not recognised". **Checked locally.**
3. A QR link fills the key, finds the unit and leaves no key in the address bar. **Checked locally.**
4. A manifest with any offset other than the four, or a bad size, is refused. **Checked locally (0x9000 test).**
5. The site build stops if a key is in its output (plain, dashed or lower case), and also if unit folders are present but no keys could be loaded. **Checked.**
6. JS and Python agree on the folder for random keys. **300/300.**
7. Firmware compiles with no_fs; host tests pass; the INFO row renders. **Checked.**
8. On a board: the identity line arrives after the page's reset; a flash keeps INFO/MAINT values; the version shows afterwards; a unit mismatch blocks. **Needs a board.**
9. Windows + Chrome and Mac + Chrome/Edge do a full update. **Needs a board.**
10. Cancelling the port picker, a unit mismatch and a missing identity line each leave the page usable for another try; the tick resets. **Checked locally with a simulated port.**
