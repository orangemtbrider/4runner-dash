#pragma once
#include <cstdint>
struct esp_task_wdt_config_t { uint32_t timeout_ms; uint32_t idle_core_mask; bool trigger_panic; };
inline int esp_task_wdt_reconfigure(const esp_task_wdt_config_t *) { return 0; }
inline int esp_task_wdt_add(void *) { return 0; }
inline int esp_task_wdt_reset() { return 0; }
typedef enum { ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT, ESP_RST_WDT } esp_reset_reason_t;
inline esp_reset_reason_t esp_reset_reason() { return ESP_RST_POWERON; }
