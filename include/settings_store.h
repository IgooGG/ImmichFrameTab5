#pragma once

#include "frame_settings.h"

#include <cstddef>
#include <cstdint>

constexpr std::size_t kSettingsRecordSize = 441;

struct DeviceConfig {
  FrameSettings frame{};
  char wifiSsid[33]{};
  char wifiPassword[65]{};
  char immichUrl[193]{};
  char immichApiKey[129]{};
};

enum class FileReadResult : std::uint8_t { Ok, Missing, IoError, TooLarge };

enum class StoreResult : std::uint8_t {
  Ok,
  Missing,
  Corrupt,
  IoError,
  InvalidConfig,
  WriteFailed,
  VerifyFailed,
  GenerationExhausted,
};

class SettingsFiles {
 public:
  virtual ~SettingsFiles() = default;
  virtual FileReadResult read(std::uint8_t slot, std::uint8_t* output,
                              std::size_t capacity, std::size_t& bytesRead) = 0;
  virtual bool write(std::uint8_t slot, const std::uint8_t* input,
                     std::size_t size) = 0;
};

bool isCompleteConfig(const DeviceConfig& config);
bool encodeSettingsRecord(const DeviceConfig& config, std::uint32_t generation,
                          std::uint8_t* output, std::size_t capacity);
bool decodeSettingsRecord(const std::uint8_t* input, std::size_t size,
                          DeviceConfig& config, std::uint32_t& generation);

class SettingsStore {
 public:
  explicit SettingsStore(SettingsFiles& files) : files_(files) {}

  StoreResult load(DeviceConfig& config, std::uint32_t& generation);
  StoreResult save(const DeviceConfig& config, std::uint32_t& generation);

 private:
  SettingsFiles& files_;
};
