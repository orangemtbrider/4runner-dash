# Release tools: per-unit update keys and images

`hakari_unit.py` gives each sold dash a unit ID, an update key and its own
firmware image, published on the site's update page (`/update/`).

How the key works:
- The key is 16 characters from `0123456789ABCDEFGHJKMNPQRSTVWXYZ` (no I, L, O, U):
  15 random (75 bits) plus one check character, so most typos are caught.
- The site never holds a key. Each unit's files sit in `/u/<first 32 hex of
  SHA-256("hakari-unit-v1|" + key)>/`. The page hashes what the buyer types and
  loads that folder's `manifest.json`. A wrong key finds nothing.
- Keys are reusable for the life of the dash. `rotate` issues a new one and the
  old one stops working at the next site deploy.
- The QR code on the card opens `/update/#k=<key>`. The part after `#` is never
  sent to the server, and the page wipes it from the address bar.

Where things live (none of it in this public repo):
- `~/.hakari/units/<order>/unit.json`: unit ID and key (private; the Mac's
  FileVault disk, outside iCloud and git).
- `~/.hakari/units/<order>/sketch-extra/`: that order's `local_config.h` and any
  boot-screen files.
- The site's `units-out/u/<hash>/`: the built images and `manifest.json`, which
  the site build copies to `/u/`. The site build stops if any key shows up in
  its output.

Typical order:

    export HAKARI_SITE_UNITS="/Volumes/TOSHIBA EXT/Hakari Gauge/site/units-out"
    python3 -I tools/release/hakari_unit.py new cameron
    # copy the order's local_config.h (+ boot files) into ~/.hakari/units/cameron/sketch-extra/
    python3 -I tools/release/hakari_unit.py build cameron
    python3 -I tools/release/hakari_unit.py card cameron    # print, put in the box

Releasing a new version: bump `FW_VERSION` in the sketch, then `build` every
order. Each unit keeps the version it replaces as "previous" for rollback.
