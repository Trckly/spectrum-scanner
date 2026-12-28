#include "include/led_blinker.h"

LedBlinker::LedBlinker(const gpio_num_t pin) : pin_(pin) {
  const gpio_config_t cfg = {
    .pin_bit_mask = 1ULL << pin_,
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
  };

  ESP_ERROR_CHECK(gpio_config(&cfg));
}

void LedBlinker::start() {
  BaseType_t ok = xTaskCreate(task_entry, "led_blinker", 3072, this, tskIDLE_PRIORITY + 1, &task_handle_);
  if (ok == pdFAIL) {
    ESP_LOGE("main", "Unable to create blink led task");
  }
}

void LedBlinker::task_entry(void *arg) {
  static_cast<LedBlinker *>(arg)->run();
  vTaskDelete(nullptr);
}

void LedBlinker::run() {
  TickType_t last_wake_time = xTaskGetTickCount();
  for (;;) {
    led_state = !led_state;

    ESP_ERROR_CHECK(gpio_set_level(pin_, led_state));
    xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(500));
  }
}
