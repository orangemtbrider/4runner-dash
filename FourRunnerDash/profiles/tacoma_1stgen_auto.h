// Vehicle profile: Tacoma 1st gen '99-'04 automatic
// Pick it in local_config.h with:  #include "profiles/tacoma_1stgen_auto.h"
// Every value can be overridden: #define it in local_config.h ABOVE the #include.
#ifdef PROFILE_NAME
#error "Two vehicle profiles picked: keep one #include \"profiles/...\" in local_config.h"
#endif
#define PROFILE_NAME "Tacoma 1st gen '99-'04 automatic"
//
// UNVERIFIED: assumes the '99-'04 Tacoma automatic answers Toyota's mode 01 PID B4
// like the '99-'02 4Runner (same engines and ECU generation). Nobody has checked
// it on a Tacoma for this project. If TRANS stays N/A, switch to
// tacoma_1stgen_no_trans.h. 4-cylinders have one bank, so bank 2 fuel trims show N/A.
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
#define TRANS_SOURCE   TRANS_PID_B4
#endif
#ifndef HERO_LAYOUT
#define HERO_LAYOUT    HERO_TRANS_COOLANT
#endif
#ifndef OIL_INTERVAL_KM
#define OIL_INTERVAL_KM 5000         // Alex's default, not a Toyota figure: set per owner
#endif
#ifndef THERMO_OK_C
#define THERMO_OK_C    80           // UNVERIFIED for 2RZ/3RZ 4-cylinders: check the repair manual (5VZ-FE: 80-84 C)
#endif
