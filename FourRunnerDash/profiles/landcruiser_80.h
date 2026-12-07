// Vehicle profile: Land Cruiser 80 '96-'97 (1FZ-FE)
// Pick it in local_config.h with:  #include "profiles/landcruiser_80.h"
// Every value can be overridden: #define it in local_config.h ABOVE the #include.
#ifdef PROFILE_NAME
#error "Two vehicle profiles picked: keep one #include \"profiles/...\" in local_config.h"
#endif
#define PROFILE_NAME "Land Cruiser 80 '96-'97 (1FZ-FE)"
//
// Only '96-'97 trucks have OBD-II (16-pin port). The trans has a temperature switch,
// not a sensor the ECU reports, and owners who tried the B4 code got nothing, so
// MAIN shows coolant and battery volts in the big cards. Untested on a real truck.
#ifndef HEADER_TITLE
#define HEADER_TITLE   "LC80"       // top left of the screen, up to 11 characters
#endif
#ifndef TITLE_STYLE
#define TITLE_STYLE    1               // plain-text title on the connection screens
#endif
#ifndef TITLE_TEXT
#define TITLE_TEXT     "LC80 DASH"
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
#define THERMO_OK_C    82           // 1FZ-FE thermostat 90916-03117 starts to open ~82 C (parts listings, owner forum)
#endif
