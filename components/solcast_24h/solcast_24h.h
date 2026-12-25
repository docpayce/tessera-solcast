#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "forecast.h"

namespace esphome::solcast_24h {
struct Entry {
  Day data{};
  uint32_t start{},end{},retry{};
  const char *error{};
};
class Solcast24h : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_message(JsonObjectConst message) override;
  void poll(uint32_t now,int first,int count,bool demo);
  const Entry &entry(int i) const { return days_[i]; }
  uint32_t revision() const { return revision_; }
 private:
  void finish_(const char *why);
  Entry days_[DAYS]{};
  Interval samples_[2*N]{};
  uint32_t request_{},sent_{},revision_{},checked_{};
  int active_{};
};
}  // namespace esphome::solcast_24h
