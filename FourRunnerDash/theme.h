// =====================================================================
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
#define C_BG          0x0862   // background
#define C_TILE        0x10C4   // reading cards
#define C_EDGE        0x2146   // header line, heartbeat (off)
#define C_TEXT        0xF7BF   // main text and big numbers
#define C_DIM         0x9D36   // labels and small notes
#define C_ACCENT      0x05FF   // DASH title, pending codes
#define C_OK          0x3EF0   // good (ECU OK, gauge bars, heartbeat)
#define C_WARN        0xFD20   // warning (amber cards, badges)
#define C_CRIT        0xF800   // critical (red cards, CONFIRM buttons)
#define C_NAV         0x2124   // buttons and keypad keys
#define C_NAV_ON      0x03BF   // main buttons (READ, SCAN TRUCK, OK)
#define C_ALARM_TEXT  0x0000   // text on amber/red alarm cards
#define C_TRACK       0x2146   // gauge bar track, strip dividers
#define C_NAV_TEXT    0x6BB0   // bottom tab words, not selected
#define C_TAB_LINE    0x4D1F   // line under the selected tab

// --- Shapes ----------------------------------------------------------
// Numbers and labels use the smooth Barlow Condensed font (font_smooth.h).
#define TILE_RADIUS   12       // card corner roundness, 0-14 px
#define BUTTON_RADIUS 6       // button corner roundness, 0-14 px
#define HEADER_LINE   0       // 1 = line under the header, 0 = none

// --- Header ----------------------------------------------------------
// A vehicle profile (profiles/*.h) sets its own name; this is used when it doesn't.
#ifndef HEADER_TITLE
#define HEADER_TITLE  "4RUNNER"   // name at top left (capitals, up to 11 characters)
#endif

// --- Connection screen title -----------------------------------------
// Vehicle profiles for other trucks set a plain title (the chrome lettering spells 4RUNNER).
#ifndef TITLE_STYLE
#define TITLE_STYLE   0                // 0 = chrome 4RUNNER lettering, 1 = plain text
#endif
#ifndef TITLE_TEXT
#define TITLE_TEXT    "4RUNNER DASH"   // plain-text title (TITLE_STYLE 1, or if memory is short)
#endif
#define SUBTITLE_TEXT "D  A  S  H"     // line under the chrome lettering
