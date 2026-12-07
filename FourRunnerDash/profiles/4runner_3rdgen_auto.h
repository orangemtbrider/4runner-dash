// Vehicle profile: 4Runner 3rd gen '99-'02 automatic
// Pick it in local_config.h with:  #include "profiles/4runner_3rdgen_auto.h"
// Every value can be overridden: #define it in local_config.h ABOVE the #include.
#ifdef PROFILE_NAME
#error "Two vehicle profiles picked: keep one #include \"profiles/...\" in local_config.h"
#endif
#define PROFILE_NAME "4Runner 3rd gen '99-'02 automatic"
//
// The default when local_config.h picks no profile, and the only profile tested
// on a real truck (1999 4Runner, 5VZ-FE, automatic, K-line).
// Trans temp: Toyota mode 01 PID B4, one byte, C = A - 40, from the ScanGauge
// X-Gauge TFT code (TXD 686AF101B4 / RXF 044105B40000 / RXD 2808 / MTH 00090005FFD8).
// Reported working on '99-'02 automatics, not on '96-'98 trucks.
#ifndef HEADER_TITLE
#define HEADER_TITLE   "4RUNNER"       // top left of the screen, up to 11 characters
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
#define THERMO_OK_C    80           // 5VZ-FE thermostat opens 80-84 C (FSM, as quoted on owner forums)
#endif
