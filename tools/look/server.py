#!/usr/bin/env python3
"""Look customizer for the 4Runner Dash.

A small web page on this Mac only (http://127.0.0.1:8765). It previews every
dash screen with the sketch's real drawing code (tools/sim), checks that text
and alarms stay readable, and on Save writes FourRunnerDash/theme.h (the old
one is kept in tools/look/backups/). Flashing the board is a separate step.

Start it with "tools/Customize Look.command" (double-click) or:
    python3 tools/look/server.py
Standard library only: nothing to install.
"""
import base64
import datetime
import http.server
import json
import os
import re
import subprocess
import sys
import tempfile
import threading
import webbrowser

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
SKETCH_DIR = os.path.join(ROOT, "FourRunnerDash")
THEME_H = os.path.join(SKETCH_DIR, "theme.h")
SIM_DIR = os.path.join(ROOT, "tools", "sim")
SIM_BIN = os.path.join(SIM_DIR, "build", "dash_sim_runtime")
BACKUPS = os.path.join(HERE, "backups")
PORT = 8765

# ---------------------------------------------------------------------------
# Every setting in theme.h: key, kind, label, hint, group, limits, default.
# The defaults are the look Alex approved (identical to the original firmware).
# ---------------------------------------------------------------------------
FIELDS = [
    # key, kind, label, hint, group, extra
    ("C_BG", "color", "Background", "Behind everything", "Colours", {"default": 0x0862}),
    ("C_TILE", "color", "Cards", "The reading cards and strip", "Colours", {"default": 0x10C4}),
    ("C_TEXT", "color", "Main text", "Big numbers, selected tab, button words", "Colours", {"default": 0xF7BF}),
    ("C_DIM", "color", "Labels", "Small labels, notes, header name", "Colours", {"default": 0x9D36}),
    ("C_ACCENT", "color", "Accent", "DASH title, pending codes", "Colours", {"default": 0x05FF}),
    ("C_EDGE", "color", "Header line", "Header line, heartbeat when off", "Colours", {"default": 0x2146}),
    ("C_TRACK", "color", "Gauge track", "Empty part of gauge bars, strip dividers", "Colours", {"default": 0x2146}),
    ("C_NAV_TEXT", "color", "Tab words", "Bottom tabs that aren't selected", "Colours", {"default": 0x6BB0}),
    ("C_TAB_LINE", "color", "Selected-tab line", "Short line under the selected tab", "Colours", {"default": 0x4D1F}),
    ("C_NAV", "color", "Buttons", "Normal buttons and keypad keys", "Colours", {"default": 0x2124}),
    ("C_NAV_ON", "color", "Main buttons", "READ, SCAN TRUCK, OK, adapter in pick list", "Colours", {"default": 0x03BF}),
    ("C_OK", "color", "Good", "ECU OK, gauge bars, oil fine (green)", "Alarm colours", {"default": 0x3EF0}),
    ("C_WARN", "color", "Warning", "Amber cards, values and badges", "Alarm colours", {"default": 0xFD20}),
    ("C_CRIT", "color", "Critical", "Red cards and values, CONFIRM buttons", "Alarm colours", {"default": 0xF800}),
    ("C_ALARM_TEXT", "color", "Text on alarm cards", "Numbers on amber/red cards", "Alarm colours", {"default": 0x0000}),
    ("TILE_RADIUS", "int", "Card corners", "0 = square", "Shapes", {"min": 0, "max": 14, "default": 12, "unit": "px"}),
    ("BUTTON_RADIUS", "int", "Button corners", "0 = square", "Shapes", {"min": 0, "max": 14, "default": 6, "unit": "px"}),
    ("HEADER_LINE", "bool", "Line under header", "", "Shapes", {"default": 0}),
    ("HEADER_TITLE", "text", "Name at top left", "Capitals, numbers and . - + / % : ( ) ? ! ' ~ ,", "Header", {"default": "4RUNNER", "maxchars": 11, "charset": "smallfont"}),
    ("TITLE_STYLE", "choice", "Title style", "Connecting screen", "Title screen", {"choices": [[0, "Chrome lettering"], [1, "Plain text"]], "default": 0}),
    ("SUBTITLE_TEXT", "text", "Line under chrome title", "", "Title screen", {"default": "D  A  S  H", "maxchars": 26}),
    ("TITLE_TEXT", "text", "Plain title", "Used with Plain text style", "Title screen", {"default": "4RUNNER DASH", "maxchars": 17, "nonempty": True}),
]
KEYS = [f[0] for f in FIELDS]
FIELD = {f[0]: f for f in FIELDS}
DEFAULTS = {f[0]: f[5]["default"] for f in FIELDS}

PRESETS = [
    ("Original", "The current dark look (layout E)", dict(DEFAULTS)),
    ("Classic", "The first look: black, grey tiles, square-ish", dict(DEFAULTS, C_BG=0x0000, C_TILE=0x18E3,
        C_EDGE=0x39E7, C_TEXT=0xFFFF, C_DIM=0x8410, C_OK=0x07E0, TILE_RADIUS=6, HEADER_LINE=1)),
    ("High contrast", "Pure black, white text, bright tabs", dict(DEFAULTS, C_BG=0x0000, C_TILE=0x0000,
        C_TEXT=0xFFFF, C_DIM=0xC618, C_ACCENT=0xFFE0, C_TRACK=0x4208, C_NAV_TEXT=0xAD55, C_TAB_LINE=0xFFE0,
        C_NAV=0x31A6, C_NAV_ON=0x001F, C_OK=0x07E0, HEADER_LINE=1, C_EDGE=0x8410)),
    ("Amber retro", "Old-school amber, square-ish corners", dict(DEFAULTS, C_BG=0x0000, C_TILE=0x1880, C_EDGE=0x6200,
        C_TEXT=0xFF50, C_DIM=0xA3C0, C_ACCENT=0xFC00, C_TRACK=0x3100, C_NAV_TEXT=0x9B00, C_TAB_LINE=0xFC00,
        C_NAV=0x2100, C_NAV_ON=0x8200, C_OK=0x87E0, TILE_RADIUS=2, BUTTON_RADIUS=2)),
    ("Night", "Softer greys for dark drives; alarms stay bright", dict(DEFAULTS, C_BG=0x0000, C_TILE=0x0841,
        C_EDGE=0x2104, C_TEXT=0xE73C, C_DIM=0x7BEF, C_ACCENT=0x0418, C_TRACK=0x18C3, C_NAV_TEXT=0x6B4D,
        C_TAB_LINE=0x0418, C_OK=0x0480, C_NAV=0x1082, C_NAV_ON=0x0010)),
]

SAFE_TEXT = re.compile(r'^[ !#-\[\]-~]*$')   # printable ASCII except " and \
# Characters in FONT_SMALL (FourRunnerDash/font_smooth.h), used for the header name
SMALL_FONT = set("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .-+/%:~,()?!'")


def validate(values):
    """Clean and range-check values. Returns (clean, errors)."""
    clean, errors = {}, []
    for key in KEYS:
        _, kind, label, _, _, ex = FIELD[key]
        v = values.get(key, ex["default"])
        try:
            if kind == "text":
                v = str(v)
                if not SAFE_TEXT.match(v):
                    errors.append(f"{label}: use plain letters, numbers and symbols (no quotes or backslashes).")
                    v = ex["default"]
                if ex.get("charset") == "smallfont":
                    v = v.upper()   # the header's smooth font has capitals only
                    if any(ch not in SMALL_FONT for ch in v):
                        errors.append(f"{label}: the header font has only capitals, numbers and . - + / % : ( ) ? ! ' ~ ,")
                if len(v) > ex["maxchars"]:
                    errors.append(f"{label}: too long to fit (max {ex['maxchars']} characters).")
                if ex.get("nonempty") and not v.strip():
                    errors.append(f"{label}: can't be empty.")
            else:
                v = int(v)
                if kind == "color" and not 0 <= v <= 0xFFFF:
                    raise ValueError
                if kind == "bool" and v not in (0, 1):
                    raise ValueError
                if kind == "int" and not ex["min"] <= v <= ex["max"]:
                    errors.append(f"{label}: must be {ex['min']}-{ex['max']}.")
                    v = max(ex["min"], min(ex["max"], v))
                if kind == "choice" and v not in [c[0] for c in ex["choices"]]:
                    raise ValueError
        except (TypeError, ValueError):
            errors.append(f"{label}: not a valid value.")
            v = ex["default"]
        clean[key] = v
    return clean, errors


# --- Readability checks ------------------------------------------------------
def rgb(c):
    return (((c >> 11) & 31) * 255 // 31, ((c >> 5) & 63) * 255 // 63, (c & 31) * 255 // 31)


def lum(c):
    def ch(v):
        v /= 255
        return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
    r, g, b = (ch(x) for x in rgb(c))
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(a, b):
    la, lb = lum(a), lum(b)
    return (max(la, lb) + 0.05) / (min(la, lb) + 0.05)


def lab(c):
    def ch(v):
        v /= 255
        return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
    r, g, b = (ch(x) for x in rgb(c))
    x = (0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.95047
    y = 0.2126 * r + 0.7152 * g + 0.0722 * b
    z = (0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.08883
    f = lambda t: t ** (1 / 3) if t > 0.008856 else 7.787 * t + 16 / 116
    fx, fy, fz = f(x), f(y), f(z)
    return (116 * fy - 16, 500 * (fx - fy), 200 * (fy - fz))


def delta_e(a, b):
    return sum((p - q) ** 2 for p, q in zip(lab(a), lab(b))) ** 0.5


# (what it is, text colour key, background key, big text?)
TEXT_PAIRS = [
    ("Big numbers on cards", "C_TEXT", "C_TILE", True),
    ("Card labels", "C_DIM", "C_TILE", False),
    ("Numbers on amber alarm cards", "C_ALARM_TEXT", "C_WARN", False),
    ("Numbers on red alarm cards", "C_ALARM_TEXT", "C_CRIT", False),
    ("Amber values in the strip", "C_WARN", "C_TILE", False),
    ("Red values in the strip", "C_CRIT", "C_TILE", False),
    ("Text on the background", "C_TEXT", "C_BG", False),
    ("Labels and header name", "C_DIM", "C_BG", False),
    ("Tab words (not selected)", "C_NAV_TEXT", "C_BG", False),
    ("Accent text", "C_ACCENT", "C_BG", True),
    ("Green 'good' text", "C_OK", "C_BG", False),
    ("Amber warning text", "C_WARN", "C_BG", False),
    ("Red critical text", "C_CRIT", "C_BG", False),
    ("Words on buttons", "C_TEXT", "C_NAV", False),
    ("Words on main buttons", "C_TEXT", "C_NAV_ON", False),
    ("CONFIRM button words", "C_TEXT", "C_CRIT", False),
]
DIFF_PAIRS = [
    ("Warning vs critical", "C_WARN", "C_CRIT", 25, 40),
    ("Amber alarm card vs normal card", "C_WARN", "C_TILE", 25, 40),
    ("Red alarm card vs normal card", "C_CRIT", "C_TILE", 25, 40),
    ("Gauge bar vs its track", "C_OK", "C_TRACK", 15, 30),
    ("Good vs warning", "C_OK", "C_WARN", 15, 30),
    ("Good vs critical", "C_OK", "C_CRIT", 15, 30),
    ("Pending vs stored code colours", "C_ACCENT", "C_WARN", 0, 20),
]


def checks(v):
    """List of {what, value, level}: level 'ok', 'low' (allowed) or 'bad' (blocks Save)."""
    out = []
    for what, fg, bg, big in TEXT_PAIRS:
        r = contrast(v[fg], v[bg])
        bad, good = (2.5, 3.0) if big else (3.0, 4.5)
        level = "bad" if r < bad else "low" if r < good else "ok"
        out.append({"what": what, "value": f"{int(r * 10) / 10:.1f}:1", "level": level,
                    "need": f"{good:g}:1 recommended, below {bad:g}:1 blocked"})
    for what, a, b, bad, good in DIFF_PAIRS:
        d = delta_e(v[a], v[b])
        level = "bad" if d < bad else "low" if d < good else "ok"
        out.append({"what": what, "value": f"{d:.0f}", "level": level,
                    "need": f"difference {good}+ recommended, below {bad} blocked"})
    return out


# --- theme.h read/write --------------------------------------------------------
DEFINE = re.compile(r'^\s*#define\s+(\w+)\s+("([^"]*)"|\S+)')


def read_theme():
    vals = dict(DEFAULTS)
    try:
        with open(THEME_H) as f:
            for line in f:
                m = DEFINE.match(line)
                if m and m.group(1) in FIELD:
                    vals[m.group(1)] = m.group(3) if m.group(2).startswith('"') else int(m.group(2), 0)
    except (OSError, ValueError):
        pass
    return validate(vals)[0]


def theme_text(v):
    def c(k): return f"0x{v[k]:04X}"
    def s(k): return f'"{v[k]}"'
    return f"""// =====================================================================
//  theme.h: how the dash looks (colours, corners, titles)
// =====================================================================
// Easiest way to change this: double-click "tools/Customize Look.command".
// It shows every screen live and writes this file when you press Save.
// Hand edits work too. After any change, the dash needs a re-flash.
//
// Colours are RGB565, the screen's 16-bit format (e.g. 0xF800 = red).
// The customizer checks that text stays readable and that warning (amber)
// and critical (red) stay clearly different before it saves.
#pragma once

// --- Colours ---------------------------------------------------------
#define C_BG          {c('C_BG')}   // background
#define C_TILE        {c('C_TILE')}   // reading cards
#define C_EDGE        {c('C_EDGE')}   // header line, heartbeat (off)
#define C_TEXT        {c('C_TEXT')}   // main text and big numbers
#define C_DIM         {c('C_DIM')}   // labels and small notes
#define C_ACCENT      {c('C_ACCENT')}   // DASH title, pending codes
#define C_OK          {c('C_OK')}   // good (ECU OK, gauge bars, heartbeat)
#define C_WARN        {c('C_WARN')}   // warning (amber cards, badges)
#define C_CRIT        {c('C_CRIT')}   // critical (red cards, CONFIRM buttons)
#define C_NAV         {c('C_NAV')}   // buttons and keypad keys
#define C_NAV_ON      {c('C_NAV_ON')}   // main buttons (READ, SCAN TRUCK, OK)
#define C_ALARM_TEXT  {c('C_ALARM_TEXT')}   // text on amber/red alarm cards
#define C_TRACK       {c('C_TRACK')}   // gauge bar track, strip dividers
#define C_NAV_TEXT    {c('C_NAV_TEXT')}   // bottom tab words, not selected
#define C_TAB_LINE    {c('C_TAB_LINE')}   // line under the selected tab

// --- Shapes ----------------------------------------------------------
// Numbers and labels use the smooth Barlow Condensed font (font_smooth.h).
#define TILE_RADIUS   {v['TILE_RADIUS']}       // card corner roundness, 0-14 px
#define BUTTON_RADIUS {v['BUTTON_RADIUS']}       // button corner roundness, 0-14 px
#define HEADER_LINE   {v['HEADER_LINE']}       // 1 = line under the header, 0 = none

// --- Header ----------------------------------------------------------
// A vehicle profile (profiles/*.h) sets its own name; this is used when it doesn't.
#ifndef HEADER_TITLE
#define HEADER_TITLE  {s('HEADER_TITLE')}   // name at top left (capitals, up to 11 characters)
#endif

// --- Connection screen title -----------------------------------------
// Vehicle profiles for other trucks set a plain title (the chrome lettering spells 4RUNNER).
#ifndef TITLE_STYLE
#define TITLE_STYLE   {v['TITLE_STYLE']}                // 0 = chrome 4RUNNER lettering, 1 = plain text
#endif
#ifndef TITLE_TEXT
#define TITLE_TEXT    {s('TITLE_TEXT')}   // plain-text title (TITLE_STYLE 1, or if memory is short)
#endif
#define SUBTITLE_TEXT {s('SUBTITLE_TEXT')}     // line under the chrome lettering
"""


# --- Simulator -----------------------------------------------------------------
def sim_sources():
    srcs = [os.path.join(SKETCH_DIR, "FourRunnerDash.ino"), os.path.join(SIM_DIR, "dash_sim.cpp"),
            os.path.join(SIM_DIR, "theme_runtime.h"), os.path.join(SIM_DIR, "build_sim.sh")]
    stubs = os.path.join(SIM_DIR, "stubs")
    srcs += [os.path.join(stubs, n) for n in os.listdir(stubs)]
    return srcs


def ensure_sim():
    if os.path.exists(SIM_BIN) and all(os.path.getmtime(SIM_BIN) >= os.path.getmtime(s) for s in sim_sources()):
        return
    print("Preparing the preview (first time, or the sketch changed): about 30 seconds...", flush=True)
    subprocess.run([os.path.join(SIM_DIR, "build_sim.sh"), "runtime"], check=True)


def screen_names():
    return subprocess.run([SIM_BIN, "--list"], capture_output=True, text=True, check=True).stdout.splitlines()


SIM_LOCK = threading.Lock()


def render(v):
    with SIM_LOCK, tempfile.NamedTemporaryFile("w", suffix=".h", delete=False) as f:
        f.write(theme_text(v))
        path = f.name
    try:
        r = subprocess.run([SIM_BIN, "--raw", "--theme", path], capture_output=True, timeout=20)
        if r.returncode != 0:
            raise RuntimeError(r.stderr.decode(errors="replace"))
        return r.stdout
    finally:
        os.unlink(path)


# --- Web server ------------------------------------------------------------------
class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def allowed(self):
        # Only this Mac's own page may talk to it (blocks other websites in the browser)
        ok_hosts = {f"127.0.0.1:{PORT}", f"localhost:{PORT}"}
        if self.headers.get("Host") not in ok_hosts:
            return False
        origin = self.headers.get("Origin")
        if self.command == "POST" and origin not in {f"http://{h}" for h in ok_hosts}:
            return False
        return True

    def send(self, code, body, ctype="application/json", extra=None):
        if isinstance(body, (dict, list)):
            body = json.dumps(body).encode()
        elif isinstance(body, str):
            body = body.encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        for k, val in (extra or {}).items():
            self.send_header(k, val)
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if not self.allowed():
            return self.send(403, {"error": "forbidden"})
        if self.path in ("/", "/index.html"):
            with open(os.path.join(HERE, "index.html"), "rb") as f:
                return self.send(200, f.read(), "text/html; charset=utf-8")
        if self.path == "/api/state":
            return self.send(200, {
                "fields": [{"key": k, "kind": kd, "label": lb, "hint": h, "group": g, **ex}
                           for k, kd, lb, h, g, ex in FIELDS],
                "saved": read_theme(), "defaults": DEFAULTS, "screens": screen_names(),
                "presets": [{"name": n, "about": a, "values": p} for n, a, p in PRESETS],
            })
        self.send(404, {"error": "not found"})

    def do_POST(self):
        if not self.allowed():
            return self.send(403, {"error": "forbidden"})
        try:
            n = int(self.headers.get("Content-Length", "0"))
            if n > 100000:
                raise ValueError("too big")
            values = json.loads(self.rfile.read(n))["values"]
        except (ValueError, KeyError, TypeError):
            return self.send(400, {"error": "bad request"})
        v, errors = validate(values)
        res = checks(v)
        if self.path == "/api/render":
            try:
                frames = render(v)
            except Exception as e:  # show the problem on the page instead of a blank preview
                return self.send(500, {"error": str(e)})
            meta = base64.b64encode(json.dumps({"checks": res, "errors": errors}).encode()).decode()
            return self.send(200, frames, "application/octet-stream", {"X-Checks": meta})
        if self.path == "/api/save":
            blocked = [c["what"] for c in res if c["level"] == "bad"]
            if errors or blocked:
                return self.send(400, {"error": "Not saved", "errors": errors, "blocked": blocked})
            os.makedirs(BACKUPS, exist_ok=True)
            backup = None
            if os.path.exists(THEME_H):
                stamp = datetime.datetime.now().strftime("%Y-%m-%d_%H%M%S")
                backup = os.path.join(BACKUPS, f"theme-{stamp}.h")
                with open(THEME_H) as src, open(backup, "w") as dst:
                    dst.write(src.read())
            tmp = THEME_H + ".tmp"
            with open(tmp, "w") as f:
                f.write(theme_text(v))
            os.replace(tmp, THEME_H)
            return self.send(200, {"saved": THEME_H, "backup": backup and os.path.relpath(backup, ROOT)})
        self.send(404, {"error": "not found"})


def main():
    ensure_sim()
    try:
        srv = http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    except OSError:
        print(f"The customizer already seems to be running: http://127.0.0.1:{PORT}")
        webbrowser.open(f"http://127.0.0.1:{PORT}")
        return
    url = f"http://127.0.0.1:{PORT}"
    print(f"Look customizer running at {url}\nLeave this window open while you use it. Close it (or press Ctrl+C) to stop.", flush=True)
    if "--no-browser" not in sys.argv:
        webbrowser.open(url)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
