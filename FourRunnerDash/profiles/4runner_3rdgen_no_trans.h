// Vehicle profile: 4Runner 3rd gen '96-'98, or manual
// Pick it in local_config.h with:  #include "profiles/4runner_3rdgen_no_trans.h"
// Every value can be overridden: #define it in local_config.h ABOVE the #include.
#ifdef PROFILE_NAME
#error "Two vehicle profiles picked: keep one #include \"profiles/...\" in local_config.h"
#endif
#define PROFILE_NAME "4Runner 3rd gen '96-'98, or manual"
//
// '96-'98 trucks don't report trans temp over OBD-II (owner forums: the B4 code
// works from '99 on), and a manual has no trans temp. MAIN shows coolant and
// battery volts in the big cards instead. Untested on a real truck.
#ifndef HEADER_TITLE
#define HEADER_TITLE   "4RUNNER"       // top left of the screen, up to 11 characters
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
#define THERMO_OK_C    80           // 5VZ-FE / 3RZ-FE: 80-84 C for the 5VZ (FSM); check yours
#endif
