#pragma once

#include "settings_store.h"

class SpiffsSettingsFiles final : public SettingsFiles {
 public:
  bool begin();
  bool mounted() const { return mounted_; }
  FileReadResult read(std::uint8_t slot, std::uint8_t* output, std::size_t capacity,
                      std::size_t& bytesRead) override;
  bool write(std::uint8_t slot, const std::uint8_t* input, std::size_t size) override;

 private:
  bool mounted_ = false;
};
