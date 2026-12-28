#ifndef SPECTRUM_SCANNER_IDF_LED_BLINKER_H
#define SPECTRUM_SCANNER_IDF_LED_BLINKER_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "soc/gpio_num.h"
#include "esp_log.h"


class LedBlinker {
public:
  explicit LedBlinker(gpio_num_t pin);

  void start();

private:
  const gpio_num_t pin_;
  TaskHandle_t task_handle_ = nullptr;
  bool led_state = false;

  static void task_entry(void *arg);

  void run();
};


#endif //SPECTRUM_SCANNER_IDF_LED_BLINKER_H
