#include "CanBus.h"

#include <Arduino.h>
#include "driver/twai.h"

bool CanBus::begin(int txPin, int rxPin) {
  // NORMAL mode: the controller can transmit and will ACK received frames.
  // This is a deliberate, documented choice (see CanBus.h / safety docs).
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(
      (gpio_num_t)txPin, (gpio_num_t)rxPin, TWAI_MODE_NORMAL);
  g.rx_queue_len = 64;
  g.tx_queue_len = 8;
  twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  if (twai_driver_install(&g, &t, &f) != ESP_OK) return false;
  if (twai_start() != ESP_OK) {
    twai_driver_uninstall();
    return false;
  }
  running_ = true;
  return true;
}

bool CanBus::read(CanFrame& out, uint32_t timeoutMs) {
  if (!running_) return false;
  twai_message_t msg;
  if (twai_receive(&msg, pdMS_TO_TICKS(timeoutMs)) != ESP_OK) return false;
  if (msg.extd || msg.rtr) return false;  // Tesla buses use 11-bit data frames

  out.id = msg.identifier;
  out.dlc = msg.data_length_code > 8 ? 8 : msg.data_length_code;
  for (uint8_t i = 0; i < out.dlc; i++) out.data[i] = msg.data[i];
  out.timestampMs = millis();
  stats_.received++;
  stats_.lastFrameMs = out.timestampMs;

  twai_status_info_t s;
  if (twai_get_status_info(&s) == ESP_OK) {
    stats_.missed = s.rx_missed_count;
    stats_.busErrors = s.bus_error_count;
  }
  return true;
}

bool CanBus::transmit(uint32_t id, const uint8_t* data, uint8_t dlc, uint32_t timeoutMs) {
  if (!running_) return false;
  if (dlc > 8) dlc = 8;
  twai_message_t msg = {};
  msg.identifier = id;
  msg.extd = 0;
  msg.rtr = 0;
  msg.data_length_code = dlc;
  for (uint8_t i = 0; i < dlc; i++) msg.data[i] = data[i];

  if (twai_transmit(&msg, pdMS_TO_TICKS(timeoutMs)) != ESP_OK) {
    stats_.txErrors++;
    return false;
  }
  stats_.transmitted++;
  stats_.lastTxMs = millis();
  return true;
}

void CanBus::end() {
  if (!running_) return;
  twai_stop();
  twai_driver_uninstall();
  running_ = false;
}
