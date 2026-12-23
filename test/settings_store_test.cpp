#include "settings_store.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>

namespace {
class MemoryFiles final : public SettingsFiles {
 public:
  FileReadResult read(std::uint8_t slot, std::uint8_t* output, std::size_t capacity,
                      std::size_t& bytesRead) override {
    bytesRead = 0;
    if (!present[slot]) return FileReadResult::Missing;
    if (storedSize[slot] > capacity) return FileReadResult::TooLarge;
    std::memcpy(output, data[slot].data(), storedSize[slot]);
    bytesRead = storedSize[slot];
    return FileReadResult::Ok;
  }

  bool write(std::uint8_t slot, const std::uint8_t* input, std::size_t size) override {
    ++writeCount;
    if (failNextWrite) {
      failNextWrite = false;
      if (size > 2) {
        std::memcpy(data[slot].data(), input, 2);
        storedSize[slot] = 2;
        present[slot] = true;
      }
      return false;
    }
    assert(size <= data[slot].size());
    std::memcpy(data[slot].data(), input, size);
    storedSize[slot] = size;
    present[slot] = true;
    return true;
  }

  std::array<std::array<std::uint8_t, kSettingsRecordSize>, 2> data{};
  std::array<std::size_t, 2> storedSize{};
  std::array<bool, 2> present{};
  bool failNextWrite = false;
  std::size_t writeCount = 0;
};

DeviceConfig validConfig() {
  DeviceConfig config{};
  std::strcpy(config.wifiSsid, "home-wifi");
  std::strcpy(config.wifiPassword, "correct horse battery");
  std::strcpy(config.immichUrl, "https://photos.example.test");
  std::strcpy(config.immichApiKey, "least-privilege-test-key");
  config.frame.source = PhotoSource::AroundSeason;
  config.frame.lookbackYears = 3;
  config.frame.slideshowSeconds = 45;
  config.frame.sdCacheEnabled = false;
  return config;
}
}  // namespace

int main() {
  MemoryFiles files;
  SettingsStore store(files);
  DeviceConfig loaded{};
  std::uint32_t generation = 0;

  assert(store.load(loaded, generation) == StoreResult::Missing);
  const DeviceConfig first = validConfig();
  assert(store.save(first, generation) == StoreResult::Ok);
  assert(generation == 1);
  assert(store.load(loaded, generation) == StoreResult::Ok);
  assert(generation == 1);
  assert(loaded.frame.source == first.frame.source);
  assert(loaded.frame.lookbackYears == first.frame.lookbackYears);
  assert(loaded.frame.slideshowSeconds == first.frame.slideshowSeconds);
  assert(std::strcmp(loaded.wifiSsid, first.wifiSsid) == 0);
  assert(std::strcmp(loaded.wifiPassword, first.wifiPassword) == 0);
  assert(std::strcmp(loaded.immichUrl, first.immichUrl) == 0);
  assert(std::strcmp(loaded.immichApiKey, first.immichApiKey) == 0);

  DeviceConfig second = first;
  second.frame.slideshowSeconds = 90;
  assert(store.save(second, generation) == StoreResult::Ok);
  assert(generation == 2);
  assert(store.load(loaded, generation) == StoreResult::Ok);
  assert(generation == 2);
  assert(loaded.frame.slideshowSeconds == 90);

  DeviceConfig padded = first;
  std::memset(padded.immichApiKey, 'Z', sizeof(padded.immichApiKey));
  std::memcpy(padded.immichApiKey, "short-key", 10);
  std::array<std::uint8_t, kSettingsRecordSize> encoded{};
  assert(encodeSettingsRecord(padded, 7, encoded.data(), encoded.size()));
  const std::size_t apiKeyOffset = 11 + 6 + sizeof(padded.wifiSsid) +
                                   sizeof(padded.wifiPassword) + sizeof(padded.immichUrl);
  assert(encoded[apiKeyOffset + 10] == 0);
  for (std::size_t i = apiKeyOffset + 10; i < apiKeyOffset + sizeof(padded.immichApiKey); ++i) {
    assert(encoded[i] == 0);
  }

  // A torn newest slot must leave the preceding complete slot usable.
  files.data[1][kSettingsRecordSize - 1] ^= 0x80;
  assert(store.load(loaded, generation) == StoreResult::Ok);
  assert(generation == 1);
  assert(loaded.frame.slideshowSeconds == 45);

  // A failed update must not destroy the valid older configuration.
  files.failNextWrite = true;
  second.frame.slideshowSeconds = 120;
  assert(store.save(second, generation) == StoreResult::WriteFailed);
  assert(store.load(loaded, generation) == StoreResult::Ok);
  assert(generation == 1);
  assert(loaded.frame.slideshowSeconds == 45);

  DeviceConfig invalid = first;
  invalid.frame.lookbackYears = 0;
  const std::size_t writesBeforeInvalid = files.writeCount;
  assert(store.save(invalid, generation) == StoreResult::InvalidConfig);
  assert(files.writeCount == writesBeforeInvalid);
}
