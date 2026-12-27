#include "battery_manager.h"

battery_manager_t::battery_manager_t(const gpio_num_t pin) { // NOLINT(*-pro-type-member-init)
  pin_ = pin;

  ESP_ERROR_CHECK(adc_oneshot_io_to_channel(pin_, &unit_id_, &channel_));

  const adc_oneshot_unit_init_cfg_t adc_unit_init_cfg_ = {
    .unit_id = unit_id_,
    .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
    .ulp_mode = ADC_ULP_MODE_DISABLE
  };

  constexpr adc_oneshot_chan_cfg_t adc_chan_cfg_ = {
    .atten = ADC_ATTEN_DB_12,
    .bitwidth = ADC_BITWIDTH_DEFAULT
  };

  const adc_cali_line_fitting_config_t adc_cali_line_cfg_ = {
    .unit_id = unit_id_,
    .atten = adc_chan_cfg_.atten,
    .bitwidth = adc_chan_cfg_.bitwidth,
    .default_vref = 0
  };

  ESP_ERROR_CHECK(adc_oneshot_new_unit(&adc_unit_init_cfg_, &adc_unit_handle_));

  ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_unit_handle_, channel_, &adc_chan_cfg_));

  ESP_ERROR_CHECK(adc_cali_create_scheme_line_fitting(&adc_cali_line_cfg_, &adc_cali_handle_));
}

void battery_manager_t::start_read_battery_task() {
  BaseType_t ok = xTaskCreate(task_entry, "read_battery_worker", 3072, this, tskIDLE_PRIORITY + 1, &task_handle_);
  if (ok == pdFAIL) {
    ESP_LOGE("main", "Unable to create battery read task");
  }
}

void battery_manager_t::read_battery() const {
  TickType_t last_wake_time = xTaskGetTickCount();
  for (;;) {
    const int raw_data_average = get_average_raw_data();

    int voltage_divided_ml;
    ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc_cali_handle_, raw_data_average, &voltage_divided_ml));

    float voltage = static_cast<float>(voltage_divided_ml) * VOLTAGE_MULTIPLIER / 1000;
    voltage = std::clamp(voltage, 3.2f, 4.2f);

    const int percentage = static_cast<int>((voltage * 1000 - MIN_VOLTAGE_ML) / static_cast<float>(
                                              MAX_VOLTAGE_ML - MIN_VOLTAGE_ML) * 100);
    ESP_LOGI("Battery Manager", "battery charge: %i%%, %.2fV", percentage, voltage);

    xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(5000));
  }
}

int battery_manager_t::get_average_raw_data() const {
  int raw_data;
  int raw_data_sum = 0;
  for (int i = 0; i < BATTERY_READ_TIMES; ++i) {
    ESP_ERROR_CHECK_WITHOUT_ABORT(adc_oneshot_read(adc_unit_handle_, channel_, &raw_data));
    raw_data_sum += raw_data;
  }
  raw_data = raw_data_sum / BATTERY_READ_TIMES;
  return raw_data;
}

void battery_manager_t::task_entry(void *arg) {
  static_cast<battery_manager_t *>(arg)->read_battery();
  vTaskDelete(nullptr);
}
