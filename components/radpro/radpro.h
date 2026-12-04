#pragma once

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/time.h"
#include "esphome/components/uart/uart_component.h"
#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif
#ifdef USE_TEXT_SENSOR
#include "esphome/components/text_sensor/text_sensor.h"
#endif
#ifdef USE_BINARY_SENSOR
#include "esphome/components/binary_sensor/binary_sensor.h"
#endif
#ifdef USE_SWITCH
#include "esphome/components/switch/switch.h"
#endif
#ifdef USE_BUTTON
#include "esphome/components/button/button.h"
#endif
#ifdef USE_RADPRO_TIME
#include "esphome/components/time/real_time_clock.h"
#endif

#include <string>
#include <vector>

namespace esphome::radpro {

class RadPro : public PollingComponent {
#ifdef USE_SENSOR
  SUB_SENSOR(count_rate)
  SUB_SENSOR(dose_rate)
  SUB_SENSOR(pulse_count)
  SUB_SENSOR(battery_voltage)
  SUB_SENSOR(tube_lifetime)
  SUB_SENSOR(tube_sensitivity)
  SUB_SENSOR(clock_drift)
#endif
#ifdef USE_TEXT_SENSOR
  SUB_TEXT_SENSOR(hardware)
  SUB_TEXT_SENSOR(firmware)
  SUB_TEXT_SENSOR(device_id)
  SUB_TEXT_SENSOR(tube_type)
#endif
#ifdef USE_BINARY_SENSOR
  SUB_BINARY_SENSOR(connected)
  SUB_BINARY_SENSOR(powered)
#endif

 public:
  void add_uart(uart::UARTComponent *uart) { this->uarts_.push_back(uart); }
#ifdef USE_RADPRO_TIME
  void set_time(time::RealTimeClock *time) { this->time_ = time; }
#endif
  /// Set the counter's clock and time zone now, whatever the drift
  void sync_clock();
  void set_auto_clock_sync(bool enabled);

  void setup() override;
  void loop() override;
  void update() override;
  void dump_config() override;

 protected:
  enum class State : uint8_t {
    DISCONNECTED,  // no USB device on any of the UARTs
    SETTLING,      // discarding stale input before the next request
    IDLE,          // ready to send
    WAITING,       // request sent, waiting for the response line
  };

  // Order of the poll cycle. Power and sensitivity come before the rate that depends on them.
  enum Request : uint8_t {
    DEVICE_POWER,
    BATTERY_VOLTAGE,
    TUBE_TYPE,
    TUBE_SENSITIVITY,
    TUBE_RATE,
    TUBE_PULSE_COUNT,
    TUBE_TIME,
    // The time requests stay last: they are skipped until the ESPHome clock is valid.
    // The zone comes first so that it is corrected along with the clock.
    DEVICE_TIME_ZONE,
    DEVICE_TIME,
    REQUEST_COUNT,
    // Sent outside the poll cycle
    DEVICE_ID,
    SET_TIME_ZONE,
    SET_TIME,
  };

  void find_device_();
  void settle_(uint32_t duration_ms);
  void drain_();
  void send_(Request request);
  void send_next_();
  bool time_valid_();
  float utc_offset_hours_();
  void handle_device_time_(const char *value);
  void handle_device_time_zone_(float hours);
  void receive_();
  void handle_line_();
  void handle_value_(Request request, const char *value);
  bool handle_device_id_(const char *value);
  void handle_timeout_();
  void forget_device_();

  std::vector<uart::UARTComponent *> uarts_;
  uart::UARTComponent *uart_{nullptr};
  std::string line_;
  State state_{State::DISCONNECTED};
  Request pending_{DEVICE_ID};
  uint8_t next_request_{REQUEST_COUNT};  // REQUEST_COUNT: no poll cycle running
  uint8_t timeouts_{0};
  uint32_t state_since_{0};
  uint32_t settle_ms_{0};
  float sensitivity_{0};
  bool identified_{false};
  bool powered_{true};
#ifdef USE_RADPRO_TIME
  time::RealTimeClock *time_{nullptr};
#endif
  uint32_t last_clock_check_{0};
  bool auto_clock_sync_{true};
  bool clock_check_due_{true};  // compare the clocks at the next opportunity
  bool force_clock_sync_{false};
  bool set_time_pending_{false};
  bool set_zone_pending_{false};
};

#ifdef USE_SWITCH
class AutoClockSyncSwitch : public switch_::Switch, public Component, public Parented<RadPro> {
 public:
  void setup() override {
    const bool state = this->get_initial_state_with_restore_mode().value_or(true);
    this->write_state(state);
  }

 protected:
  void write_state(bool state) override {
    this->parent_->set_auto_clock_sync(state);
    this->publish_state(state);
  }
};
#endif

#ifdef USE_BUTTON
class SyncClockButton : public button::Button, public Parented<RadPro> {
 protected:
  void press_action() override { this->parent_->sync_clock(); }
};
#endif

}  // namespace esphome::radpro
