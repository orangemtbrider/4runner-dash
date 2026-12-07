// Stress-harness watchdog: records the longest time between feeds, so any
// stretch of loop() that would trip the board's task watchdog shows up.
#pragma once
#include <cstdint>
struct esp_task_wdt_config_t { uint32_t timeout_ms; uint32_t idle_core_mask; bool trigger_panic; };
extern uint32_t simWdtTimeoutMs;
void simWdtFeed();
inline int esp_task_wdt_reconfigure(const esp_task_wdt_config_t *c) { simWdtTimeoutMs = c->timeout_ms; return 0; }
inline int esp_task_wdt_add(void *) { simWdtFeed(); return 0; }
inline int esp_task_wdt_reset() { simWdtFeed(); return 0; }
typedef enum { ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT, ESP_RST_WDT } esp_reset_reason_t;
extern esp_reset_reason_t simResetReason;
inline esp_reset_reason_t esp_reset_reason() { return simResetReason; }
