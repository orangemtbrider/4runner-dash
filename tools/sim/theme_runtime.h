// Simulator-only stand-in for FourRunnerDash/theme.h: the same names, but each
// value is read at run time from a theme file (dash_sim --theme FILE), so the
// look customizer can redraw instantly. Keep this list in step with theme.h.
#pragma once
namespace simtheme { long num(const char *k); const char *str(const char *k); }
#define C_BG          ((uint16_t)simtheme::num("C_BG"))
#define C_TILE        ((uint16_t)simtheme::num("C_TILE"))
#define C_EDGE        ((uint16_t)simtheme::num("C_EDGE"))
#define C_TEXT        ((uint16_t)simtheme::num("C_TEXT"))
#define C_DIM         ((uint16_t)simtheme::num("C_DIM"))
#define C_ACCENT      ((uint16_t)simtheme::num("C_ACCENT"))
#define C_OK          ((uint16_t)simtheme::num("C_OK"))
#define C_WARN        ((uint16_t)simtheme::num("C_WARN"))
#define C_CRIT        ((uint16_t)simtheme::num("C_CRIT"))
#define C_NAV         ((uint16_t)simtheme::num("C_NAV"))
#define C_NAV_ON      ((uint16_t)simtheme::num("C_NAV_ON"))
#define C_ALARM_TEXT  ((uint16_t)simtheme::num("C_ALARM_TEXT"))
#define C_TRACK       ((uint16_t)simtheme::num("C_TRACK"))
#define C_NAV_TEXT    ((uint16_t)simtheme::num("C_NAV_TEXT"))
#define C_TAB_LINE    ((uint16_t)simtheme::num("C_TAB_LINE"))
#define TILE_RADIUS   ((int)simtheme::num("TILE_RADIUS"))
#define BUTTON_RADIUS ((int)simtheme::num("BUTTON_RADIUS"))
#define HEADER_LINE   ((int)simtheme::num("HEADER_LINE"))
#define HEADER_TITLE  simtheme::str("HEADER_TITLE")
#define TITLE_STYLE   ((int)simtheme::num("TITLE_STYLE"))
#define TITLE_TEXT    simtheme::str("TITLE_TEXT")
#define SUBTITLE_TEXT simtheme::str("SUBTITLE_TEXT")
