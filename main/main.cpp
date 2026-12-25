#include <algorithm>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <esp_task_wdt.h>
#include <esp_system.h>
#include "battery_manager.h"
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

static void blink_led(void *pvParameters) {
  constexpr gpio_num_t pin = GPIO_NUM_27;
  constexpr gpio_config_t cfg = {
    .pin_bit_mask = 1ULL << pin,
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
  };
  const esp_err_t gcfg_ret = gpio_config(&cfg);
  ESP_ERROR_CHECK(gcfg_ret);

  uint32_t led_level = 0;

  TickType_t last_wake_time = xTaskGetTickCount();
  for (;;) {
    led_level = led_level == 0 ? 1 : 0;

    gpio_set_level(pin, led_level);
    xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(500));
  }
}

extern "C" void app_main(void) {
  battery_manager_t battery_manager(GPIO_NUM_34);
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

  TaskHandle_t blinker_handle = nullptr;
  BaseType_t blinker_task_return = xTaskCreate(blink_led, "blink_led", 3072, nullptr, tskIDLE_PRIORITY + 1,
                                               &blinker_handle);
  if (blinker_task_return == pdFAIL) {
    ESP_LOGE("main", "Unable to create blink led task");
  }

  TaskHandle_t read_battery_handle = nullptr;
  BaseType_t battery_task_return = xTaskCreate(battery_manager.read_battery, "battery_handle", 3072, nullptr, tskIDLE_PRIORITY + 1,
                                               &read_battery_handle);
  if (battery_task_return == pdFAIL) {
    ESP_LOGE("main", "Unable to create battery read task");
  }
}
