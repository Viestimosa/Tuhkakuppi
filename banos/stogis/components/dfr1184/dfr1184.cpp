#include "dfr1184.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include <cmath>

namespace esphome {
namespace dfr1184 {

#ifdef ESPHOME_LOG_TAG
ESPHOME_LOG_TAG(TAG, "dfr1184");
#else
static const char *const TAG = "dfr1184";
#endif

// Register addresses. They are the register bytes of the wiki's UART frames
// (0xCC 0x20 0x01 <channel> / 0xBB 0x31 0x03) and are shared by the I2C path of the DFRobot library.
// Confirm against CHANNEL_SELECT_ADDRESS / CHANNEL_DATA_ADDRESS in DFRobot_ADS1115_0_10V.h.
static const uint8_t REG_CHANNEL_SELECT = 0x20;
static const uint8_t REG_CHANNEL_DATA = 0x31;

// DFRobot's library waits 50 ms after a channel switch over I2C.
static const uint32_t CHANNEL_SWITCH_DELAY_MS = 50;

// Input range is 0-10 V = 1,000,000 counts of 1/100 mV. Anything far above that is a garbled read.
static const uint32_t MAX_VALID_RAW = 1500000;

void DFR1184Component::dump_config() {
  ESP_LOGCONFIG(TAG, "DFR1184 0-10V ADC (I2C mode):");
  LOG_I2C_DEVICE(this);
  LOG_UPDATE_INTERVAL(this);
  LOG_SENSOR("  ", "Channel 1", this->channel_[0]);
  LOG_SENSOR("  ", "Channel 2", this->channel_[1]);
}

void DFR1184Component::update() {
  if (this->state_ != State::IDLE) {
    ESP_LOGW(TAG, "Previous measurement still running, skipping this update");
    return;
  }
  this->channel_index_ = 0;
  this->had_error_ = false;
  this->state_ = State::SELECT;
}

void DFR1184Component::fail_channel_(const char *what) {
  ESP_LOGW(TAG, "Channel %d: %s", (int) this->channel_index_ + 1, what);
  this->had_error_ = true;
  if (this->channel_[this->channel_index_] != nullptr)
    this->channel_[this->channel_index_]->publish_state(NAN);
  this->channel_index_++;
  this->state_ = State::SELECT;
}

void DFR1184Component::loop() {
  switch (this->state_) {
    case State::IDLE:
      return;

    case State::SELECT: {
      // Skip channels that have no sensor configured
      while (this->channel_index_ < 2 && this->channel_[this->channel_index_] == nullptr)
        this->channel_index_++;
      if (this->channel_index_ >= 2) {
        if (this->had_error_)
          this->status_set_warning();
        else
          this->status_clear_warning();
        this->state_ = State::IDLE;
        return;
      }
      const uint8_t cmd[2] = {REG_CHANNEL_SELECT, static_cast<uint8_t>(this->channel_index_ + 1)};
      if (this->write(cmd, 2) != i2c::ERROR_OK) {
        this->fail_channel_("selecting the channel failed");
        return;
      }
      this->select_time_ = millis();
      this->state_ = State::WAIT;
      return;
    }

    case State::WAIT: {
      if (millis() - this->select_time_ < CHANNEL_SWITCH_DELAY_MS)
        return;
      const uint8_t reg = REG_CHANNEL_DATA;
      uint8_t buf[3] = {0, 0, 0};
      if (this->write(&reg, 1) != i2c::ERROR_OK || this->read(buf, 3) != i2c::ERROR_OK) {
        this->fail_channel_("reading the voltage failed");
        return;
      }
      const uint32_t raw = (static_cast<uint32_t>(buf[0]) << 16) | (static_cast<uint32_t>(buf[1]) << 8) | buf[2];
      if (raw > MAX_VALID_RAW) {
        this->fail_channel_("implausible reading, ignored");
        return;
      }
      const float volts = static_cast<float>(raw) / 100000.0f;  // raw is 1/100 mV
      ESP_LOGD(TAG, "Channel %d: raw=%u -> %.3f V", (int) this->channel_index_ + 1, (unsigned) raw, volts);
      this->channel_[this->channel_index_]->publish_state(volts);
      this->channel_index_++;
      this->state_ = State::SELECT;
      return;
    }
  }
}

}  // namespace dfr1184
}  // namespace esphome
