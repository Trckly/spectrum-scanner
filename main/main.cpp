#include <algorithm>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <esp_task_wdt.h>
#include <esp_system.h>
#include "battery_manager.h"
#include "led_blinker.h"
#include "driver/gpio.h"

static void print_uptime(void *pvParameters) {
  esp_err_t error = esp_task_wdt_add(nullptr);
  ESP_ERROR_CHECK_WITHOUT_ABORT(error);

  TickType_t last_wake_time;
  constexpr TickType_t frequency = pdMS_TO_TICKS(1000);
  BaseType_t was_delayed;

  last_wake_time = xTaskGetTickCount();
  for (;;) {
    esp_task_wdt_reset();

    int64_t time_elapsed = esp_timer_get_time();
    ESP_LOGI("main", "Uptime: %" PRId64 "s", time_elapsed / 1000000);
    was_delayed = xTaskDelayUntil(&last_wake_time, frequency);
    if (was_delayed == pdFALSE) {
      ESP_LOGW("main", "Print uptime missed deadline!");
    }
  }
}

extern "C" void app_main(void) {
  static BatteryManager battery_manager(GPIO_NUM_34);
  static LedBlinker led_blinker(GPIO_NUM_27);
  const esp_reset_reason_t reset_reason = esp_reset_reason();
  if (reset_reason != ESP_RST_POWERON) {
    ESP_LOGW("main", "Reset reason: %i", reset_reason);
  }

  ESP_LOGI("main", "Starting Spectrum Scanner...");

  TaskHandle_t uptime_handle = nullptr;
  BaseType_t uptime_task_return = xTaskCreate(print_uptime, "print_uptime", 3072, nullptr, tskIDLE_PRIORITY + 1,
                                              &uptime_handle);
  if (uptime_task_return == pdFAIL) {
    ESP_LOGE("main", "Unable to create print uptime task");
  }

  led_blinker.start();

  battery_manager.start_read_battery_task();
}
