#ifndef SPECTRUM_SCANNER_IDF_BATTERY_MANAGER_H
#define SPECTRUM_SCANNER_IDF_BATTERY_MANAGER_H
#include "esp_adc/adc_oneshot.h"
#include "hal/adc_types.h"
#include "soc/gpio_num.h"


class battery_manager_t {
public:
  explicit battery_manager_t(gpio_num_t pin);

  void read_battery(void *pvParameters) const;

private:
  static constexpr int BATTERY_READ_TIMES = 16;
  static constexpr int VOLTAGE_MULTIPLIER = 2;
  static constexpr int MIN_VOLTAGE_ML = 3200;
  static constexpr int MAX_VOLTAGE_ML = 4200;

  gpio_num_t pin_;
  adc_unit_t unit_id_;
  adc_channel_t channel_;
  adc_oneshot_unit_handle_t adc_unit_handle_{};
  adc_cali_handle_t adc_cali_handle_{};
  adc_oneshot_unit_init_cfg_t adc_unit_init_cfg_ = {
    .unit_id = unit_id_,
    .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
    .ulp_mode = ADC_ULP_MODE_DISABLE
  };
  adc_oneshot_chan_cfg_t adc_chan_cfg_ = {
    .atten = ADC_ATTEN_DB_12,
    .bitwidth = ADC_BITWIDTH_DEFAULT
  };
  adc_cali_line_fitting_config_t adc_cali_line_cfg_ = {
    .unit_id = unit_id_,
    .atten = adc_chan_cfg_.atten,
    .bitwidth = adc_chan_cfg_.bitwidth,
    .default_vref = 0
  };

  [[nodiscard]] int get_average_raw_data() const;
};


#endif //SPECTRUM_SCANNER_IDF_BATTERY_MANAGER_H
