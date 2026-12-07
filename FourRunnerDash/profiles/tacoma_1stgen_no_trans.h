// Vehicle profile: Tacoma 1st gen '95-'98, or manual
// Pick it in local_config.h with:  #include "profiles/tacoma_1stgen_no_trans.h"
// Every value can be overridden: #define it in local_config.h ABOVE the #include.
#ifdef PROFILE_NAME
#error "Two vehicle profiles picked: keep one #include \"profiles/...\" in local_config.h"
#endif
#define PROFILE_NAME "Tacoma 1st gen '95-'98, or manual"
//
// No trans temp (pre-'99 trucks don't report it; manuals have none). MAIN shows
// coolant and battery volts in the big cards. Untested on a real truck.
// OBD-II arrived for the '96 model year: a '95 truck has no 16-pin OBD-II port.
#ifndef HEADER_TITLE
#define HEADER_TITLE   "TACOMA"       // top left of the screen, up to 11 characters
#endif
#ifndef TITLE_STYLE
#define TITLE_STYLE    1               // plain-text title on the connection screens
#endif
#ifndef TITLE_TEXT
#define TITLE_TEXT     "TACOMA DASH"
#endif
#ifndef TRANS_SOURCE
#define TRANS_SOURCE   TRANS_NONE
#endif
#ifndef HERO_LAYOUT
#define HERO_LAYOUT    HERO_COOLANT_VOLTS
#endif
#ifndef OIL_INTERVAL_KM
#define OIL_INTERVAL_KM 5000         // Alex's default, not a Toyota figure: set per owner
#endif
#ifndef THERMO_OK_C
#define THERMO_OK_C    80           // UNVERIFIED for 2RZ/3RZ 4-cylinders: check the repair manual (5VZ-FE: 80-84 C)
#endif
