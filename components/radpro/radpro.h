#pragma once

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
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
    REQUEST_COUNT,
    DEVICE_ID,  // sent on its own, before polling starts
  };

  void find_device_();
  void settle_(uint32_t duration_ms);
  void drain_();
  void send_(Request request);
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
};

}  // namespace esphome::radpro
