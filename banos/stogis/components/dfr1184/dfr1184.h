#pragma once

#include "esphome/core/component.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/components/sensor/sensor.h"

namespace esphome {
namespace dfr1184 {

/// DFRobot DFR1184 0-10V dual channel ADC module, I2C mode.
/// Protocol (from DFRobot_ADS1115_0_10V.cpp):
///   1. write [REG_CHANNEL_SELECT, channel(1|2)]  and wait ~50 ms for the module to switch
///   2. write [REG_CHANNEL_DATA], then read 3 bytes (big endian) = voltage in 1/100 mV
class DFR1184Component : public PollingComponent, public i2c::I2CDevice {
 public:
  void dump_config() override;
  void update() override;
  void loop() override;

  void set_channel_1_sensor(sensor::Sensor *s) { this->channel_[0] = s; }
  void set_channel_2_sensor(sensor::Sensor *s) { this->channel_[1] = s; }

 protected:
  enum class State : uint8_t { IDLE, SELECT, WAIT };

  void fail_channel_(const char *what);

  sensor::Sensor *channel_[2]{nullptr, nullptr};
  State state_{State::IDLE};
  uint8_t channel_index_{0};
  bool had_error_{false};
  uint32_t select_time_{0};
};

}  // namespace dfr1184
}  // namespace esphome
