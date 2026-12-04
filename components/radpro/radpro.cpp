#include "radpro.h"

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#include <cmath>
#include <cstring>

namespace esphome::radpro {

static const char *const TAG = "radpro";

// The protocol asks for about 100 ms before discarding stale input after opening the port
static constexpr uint32_t OPEN_SETTLE_MS = 500;
static constexpr uint32_t RESYNC_SETTLE_MS = 200;
static constexpr uint32_t IDENTIFY_RETRY_MS = 5000;
static constexpr uint32_t RESPONSE_TIMEOUT_MS = 1500;
static constexpr uint8_t MAX_TIMEOUTS = 3;
static constexpr size_t MAX_LINE_LENGTH = 160;

static const char *request_name(uint8_t request) {
  // Indexed by RadPro::Request
  static const char *const NAMES[] = {"devicePower", "deviceBatteryVoltage", "tubeType", "tubeSensitivity",
                                      "tubeRate",    "tubePulseCount",       "tubeTime", "",
                                      "deviceId"};
  return NAMES[request];
}

void RadPro::setup() {
  this->line_.reserve(MAX_LINE_LENGTH);
#ifdef USE_BINARY_SENSOR
  if (this->connected_binary_sensor_ != nullptr)
    this->connected_binary_sensor_->publish_state(false);
#endif
}

void RadPro::dump_config() {
  ESP_LOGCONFIG(TAG, "Rad Pro:");
  ESP_LOGCONFIG(TAG, "  USB serial channels: %u", static_cast<unsigned>(this->uarts_.size()));
  LOG_UPDATE_INTERVAL(this);
}

void RadPro::update() {
  // Start a new poll cycle unless the previous one is still running
  if (this->identified_ && this->next_request_ == REQUEST_COUNT)
    this->next_request_ = 0;
}

void RadPro::loop() {
  if (this->uart_ != nullptr && !this->uart_->is_connected()) {
    ESP_LOGI(TAG, "USB device disconnected");
    this->forget_device_();
    this->uart_ = nullptr;
    this->state_ = State::DISCONNECTED;
  }

  switch (this->state_) {
    case State::DISCONNECTED:
      this->find_device_();
      break;

    case State::SETTLING:
      this->drain_();
      if (millis() - this->state_since_ >= this->settle_ms_)
        this->state_ = State::IDLE;
      break;

    case State::IDLE:
      if (!this->identified_) {
        this->send_(DEVICE_ID);
      } else if (this->next_request_ < REQUEST_COUNT) {
        this->send_(static_cast<Request>(this->next_request_++));
      }
      break;

    case State::WAITING:
      this->receive_();
      if (this->state_ == State::WAITING && millis() - this->state_since_ >= RESPONSE_TIMEOUT_MS)
        this->handle_timeout_();
      break;
  }
}

void RadPro::find_device_() {
  for (auto *uart : this->uarts_) {
    if (uart->is_connected()) {
      ESP_LOGI(TAG, "USB serial device connected");
      this->uart_ = uart;
      this->timeouts_ = 0;
      this->settle_(OPEN_SETTLE_MS);
      return;
    }
  }
}

void RadPro::settle_(uint32_t duration_ms) {
  this->settle_ms_ = duration_ms;
  this->state_since_ = millis();
  this->state_ = State::SETTLING;
}

void RadPro::drain_() {
  uint8_t byte;
  while (this->uart_->available() > 0 && this->uart_->read_byte(&byte)) {
  }
  this->line_.clear();
}

void RadPro::send_(Request request) {
  char command[48];
  int length = snprintf(command, sizeof(command), "GET %s\r\n", request_name(request));
  this->line_.clear();
  this->pending_ = request;
  this->uart_->write_array(reinterpret_cast<const uint8_t *>(command), length);
  this->state_since_ = millis();
  this->state_ = State::WAITING;
}

void RadPro::receive_() {
  uint8_t byte;
  while (this->uart_->available() > 0 && this->uart_->read_byte(&byte)) {
    if (byte == '\n') {
      this->handle_line_();
      return;
    }
    if (byte != '\r' && this->line_.size() < MAX_LINE_LENGTH)
      this->line_.push_back(static_cast<char>(byte));
  }
}

void RadPro::handle_line_() {
  const char *line = this->line_.c_str();
  const bool ok = strncmp(line, "OK", 2) == 0 && (line[2] == ' ' || line[2] == '\0');

  if (!ok && strcmp(line, "ERROR") != 0) {
    // Noise or a partial line: keep waiting until the timeout
    ESP_LOGV(TAG, "Ignoring '%s'", line);
    this->line_.clear();
    return;
  }

  this->timeouts_ = 0;
  this->state_ = State::IDLE;
  const char *value = ok && line[2] == ' ' ? line + 3 : "";

  if (this->pending_ == DEVICE_ID) {
    if (!ok || !this->handle_device_id_(value)) {
      ESP_LOGW(TAG, "Unexpected deviceId response '%s'", line);
      this->settle_(IDENTIFY_RETRY_MS);
    }
  } else if (ok) {
    this->handle_value_(this->pending_, value);
  } else {
    // Not every model or firmware version supports every property
    ESP_LOGD(TAG, "%s is not supported by this device", request_name(this->pending_));
  }
}

bool RadPro::handle_device_id_(const char *value) {
  // [hardware-id];[software-id];[device-id]
  const std::string text = value;
  const size_t first = text.find(';');
  const size_t second = first == std::string::npos ? std::string::npos : text.find(';', first + 1);
  if (second == std::string::npos)
    return false;

  const std::string hardware = text.substr(0, first);
  const std::string firmware = text.substr(first + 1, second - first - 1);
  const std::string device_id = text.substr(second + 1);
  ESP_LOGI(TAG, "Found %s running %s", hardware.c_str(), firmware.c_str());

#ifdef USE_TEXT_SENSOR
  if (this->hardware_text_sensor_ != nullptr)
    this->hardware_text_sensor_->publish_state(hardware);
  if (this->firmware_text_sensor_ != nullptr)
    this->firmware_text_sensor_->publish_state(firmware);
  if (this->device_id_text_sensor_ != nullptr)
    this->device_id_text_sensor_->publish_state(device_id);
#endif
#ifdef USE_BINARY_SENSOR
  if (this->connected_binary_sensor_ != nullptr)
    this->connected_binary_sensor_->publish_state(true);
#endif

  this->identified_ = true;
  this->next_request_ = 0;  // poll right away
  return true;
}

void RadPro::handle_value_(Request request, const char *value) {
  if (request == TUBE_TYPE) {
#ifdef USE_TEXT_SENSOR
    if (this->tube_type_text_sensor_ != nullptr &&
        (!this->tube_type_text_sensor_->has_state() || this->tube_type_text_sensor_->state != value))
      this->tube_type_text_sensor_->publish_state(value);
#endif
    return;
  }

  const auto number = parse_number<float>(value);
  if (!number.has_value()) {
    ESP_LOGW(TAG, "Invalid %s value '%s'", request_name(request), value);
    return;
  }

  switch (request) {
    case DEVICE_POWER:
      this->powered_ = *number != 0;
#ifdef USE_BINARY_SENSOR
      if (this->powered_binary_sensor_ != nullptr)
        this->powered_binary_sensor_->publish_state(this->powered_);
#endif
      break;

    case TUBE_SENSITIVITY:
      this->sensitivity_ = *number;
#ifdef USE_SENSOR
      if (this->tube_sensitivity_sensor_ != nullptr)
        this->tube_sensitivity_sensor_->publish_state(*number);
#endif
      break;

    case TUBE_RATE: {
#ifdef USE_SENSOR
      // A powered-off counter measures nothing, so report unknown instead of its reading
      const float rate = this->powered_ ? *number : NAN;
      if (this->count_rate_sensor_ != nullptr)
        this->count_rate_sensor_->publish_state(rate);
      if (this->dose_rate_sensor_ != nullptr)
        this->dose_rate_sensor_->publish_state(this->sensitivity_ > 0 ? rate / this->sensitivity_ : NAN);
#endif
      break;
    }

#ifdef USE_SENSOR
    case BATTERY_VOLTAGE:
      if (this->battery_voltage_sensor_ != nullptr)
        this->battery_voltage_sensor_->publish_state(*number);
      break;

    case TUBE_PULSE_COUNT:
      if (this->pulse_count_sensor_ != nullptr)
        this->pulse_count_sensor_->publish_state(*number);
      break;

    case TUBE_TIME:
      if (this->tube_lifetime_sensor_ != nullptr)
        this->tube_lifetime_sensor_->publish_state(*number);
      break;
#endif

    default:
      break;
  }
}

void RadPro::handle_timeout_() {
  ESP_LOGD(TAG, "No response to GET %s", request_name(this->pending_));

  if (!this->identified_) {
    this->settle_(IDENTIFY_RETRY_MS);
    return;
  }

  if (++this->timeouts_ >= MAX_TIMEOUTS) {
    ESP_LOGW(TAG, "Device stopped responding");
    this->forget_device_();
    this->settle_(IDENTIFY_RETRY_MS);
    return;
  }

  this->settle_(RESYNC_SETTLE_MS);
}

void RadPro::forget_device_() {
  const bool was_identified = this->identified_;
  this->identified_ = false;
  this->powered_ = true;
  this->sensitivity_ = 0;
  this->next_request_ = REQUEST_COUNT;
  this->timeouts_ = 0;
  this->line_.clear();
  if (!was_identified)
    return;

#ifdef USE_BINARY_SENSOR
  if (this->connected_binary_sensor_ != nullptr)
    this->connected_binary_sensor_->publish_state(false);
  if (this->powered_binary_sensor_ != nullptr)
    this->powered_binary_sensor_->invalidate_state();
#endif
#ifdef USE_SENSOR
  for (auto *sensor : {this->count_rate_sensor_, this->dose_rate_sensor_, this->pulse_count_sensor_,
                       this->battery_voltage_sensor_, this->tube_lifetime_sensor_, this->tube_sensitivity_sensor_}) {
    if (sensor != nullptr)
      sensor->publish_state(NAN);
  }
#endif
}

}  // namespace esphome::radpro
