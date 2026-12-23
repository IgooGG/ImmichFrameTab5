#include "settings_store.h"

#include <cstring>
#include <limits>

namespace {
constexpr std::uint8_t kRecordVersion = 1;
constexpr std::uint16_t kPayloadSize = 426;
constexpr std::size_t kHeaderSize = 11;
constexpr std::size_t kChecksumSize = 4;
constexpr std::size_t kChecksumOffset = kSettingsRecordSize - kChecksumSize;

struct SlotState {
  bool valid = false;
  bool present = false;
  bool ioError = false;
  std::uint32_t generation = 0;
  DeviceConfig config{};
};

bool terminated(const char* value, std::size_t capacity) {
  return value != nullptr && std::memchr(value, '\0', capacity) != nullptr;
}

bool frameSettingsValid(const FrameSettings& frame) {
  const auto source = static_cast<std::uint8_t>(frame.source);
  return source <= static_cast<std::uint8_t>(PhotoSource::AroundSeason) &&
         frame.lookbackYears >= kMinLookbackYears &&
         frame.lookbackYears <= kMaxLookbackYears &&
         frame.slideshowSeconds >= kMinSlideshowSeconds &&
         frame.slideshowSeconds <= kMaxSlideshowSeconds;
}

std::uint32_t crc32(const std::uint8_t* data, std::size_t size) {
  std::uint32_t crc = 0xFFFFFFFFu;
  for (std::size_t i = 0; i < size; ++i) {
    crc ^= data[i];
    for (std::uint8_t bit = 0; bit < 8; ++bit) {
      const std::uint32_t mask = 0u - (crc & 1u);
      crc = (crc >> 1) ^ (0xEDB88320u & mask);
    }
  }
  return ~crc;
}

void put16(std::uint8_t* out, std::uint16_t value) {
  out[0] = static_cast<std::uint8_t>(value & 0xFFu);
  out[1] = static_cast<std::uint8_t>((value >> 8) & 0xFFu);
}

void put32(std::uint8_t* out, std::uint32_t value) {
  for (std::uint8_t i = 0; i < 4; ++i) {
    out[i] = static_cast<std::uint8_t>((value >> (8u * i)) & 0xFFu);
  }
}

std::uint16_t get16(const std::uint8_t* input) {
  return static_cast<std::uint16_t>(input[0]) |
         static_cast<std::uint16_t>(static_cast<std::uint16_t>(input[1]) << 8);
}

std::uint32_t get32(const std::uint8_t* input) {
  std::uint32_t value = 0;
  for (std::uint8_t i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(input[i]) << (8u * i);
  }
  return value;
}

SlotState readSlot(SettingsFiles& files, std::uint8_t slot) {
  SlotState state{};
  std::uint8_t record[kSettingsRecordSize]{};
  std::size_t bytesRead = 0;
  const FileReadResult result = files.read(slot, record, sizeof(record), bytesRead);
  if (result == FileReadResult::Missing) return state;
  state.present = result != FileReadResult::IoError;
  if (result == FileReadResult::IoError) {
    state.ioError = true;
    return state;
  }
  std::uint32_t generation = 0;
  if (result == FileReadResult::Ok &&
      decodeSettingsRecord(record, bytesRead, state.config, generation)) {
    state.valid = true;
    state.generation = generation;
  }
  return state;
}

}  // namespace

bool isCompleteConfig(const DeviceConfig& config) {
  if (!frameSettingsValid(config.frame) || !terminated(config.wifiSsid, sizeof(config.wifiSsid)) ||
      !terminated(config.wifiPassword, sizeof(config.wifiPassword)) ||
      !terminated(config.immichUrl, sizeof(config.immichUrl)) ||
      !terminated(config.immichApiKey, sizeof(config.immichApiKey))) {
    return false;
  }
  if (config.wifiSsid[0] == '\0' || config.immichApiKey[0] == '\0') return false;
  const bool https = std::strncmp(config.immichUrl, "https://", 8) == 0 &&
                     config.immichUrl[8] != '\0';
  const bool http = std::strncmp(config.immichUrl, "http://", 7) == 0 &&
                    config.immichUrl[7] != '\0';
  return https || http;
}

bool encodeSettingsRecord(const DeviceConfig& config, std::uint32_t generation,
                          std::uint8_t* output, std::size_t capacity) {
  if (output == nullptr || capacity < kSettingsRecordSize || generation == 0 ||
      !isCompleteConfig(config)) {
    return false;
  }

  std::memset(output, 0, kSettingsRecordSize);
  output[0] = 'I';
  output[1] = 'F';
  output[2] = '5';
  output[3] = 'C';
  output[4] = kRecordVersion;
  put32(output + 5, generation);
  put16(output + 9, kPayloadSize);

  std::size_t cursor = kHeaderSize;
  output[cursor++] = static_cast<std::uint8_t>(config.frame.source);
  put16(output + cursor, config.frame.lookbackYears);
  cursor += 2;
  put16(output + cursor, config.frame.slideshowSeconds);
  cursor += 2;
  output[cursor++] = config.frame.sdCacheEnabled ? 1u : 0u;

  const char* fields[] = {config.wifiSsid, config.wifiPassword, config.immichUrl,
                          config.immichApiKey};
  const std::size_t lengths[] = {sizeof(config.wifiSsid), sizeof(config.wifiPassword),
                                 sizeof(config.immichUrl), sizeof(config.immichApiKey)};
  for (std::size_t i = 0; i < 4; ++i) {
    if (!terminated(fields[i], lengths[i])) return false;
    const std::size_t textLength = std::strlen(fields[i]);
    std::memcpy(output + cursor, fields[i], textLength + 1);
    cursor += lengths[i];
  }
  if (cursor != kChecksumOffset) return false;
  put32(output + kChecksumOffset, crc32(output, kChecksumOffset));
  return true;
}

bool decodeSettingsRecord(const std::uint8_t* input, std::size_t size,
                          DeviceConfig& config, std::uint32_t& generation) {
  if (input == nullptr || size != kSettingsRecordSize || input[0] != 'I' || input[1] != 'F' ||
      input[2] != '5' || input[3] != 'C' || input[4] != kRecordVersion ||
      get16(input + 9) != kPayloadSize || get32(input + kChecksumOffset) != crc32(input, kChecksumOffset)) {
    return false;
  }

  const std::uint32_t decodedGeneration = get32(input + 5);
  if (decodedGeneration == 0) return false;
  DeviceConfig decoded{};
  std::size_t cursor = kHeaderSize;
  decoded.frame.source = static_cast<PhotoSource>(input[cursor++]);
  decoded.frame.lookbackYears = get16(input + cursor);
  cursor += 2;
  decoded.frame.slideshowSeconds = get16(input + cursor);
  cursor += 2;
  if (input[cursor] > 1) return false;
  decoded.frame.sdCacheEnabled = input[cursor++] != 0;

  char* fields[] = {decoded.wifiSsid, decoded.wifiPassword, decoded.immichUrl,
                    decoded.immichApiKey};
  const std::size_t lengths[] = {sizeof(decoded.wifiSsid), sizeof(decoded.wifiPassword),
                                 sizeof(decoded.immichUrl), sizeof(decoded.immichApiKey)};
  for (std::size_t i = 0; i < 4; ++i) {
    std::memcpy(fields[i], input + cursor, lengths[i]);
    cursor += lengths[i];
  }
  if (cursor != kChecksumOffset || !isCompleteConfig(decoded)) return false;

  config = decoded;
  generation = decodedGeneration;
  return true;
}

StoreResult SettingsStore::load(DeviceConfig& config, std::uint32_t& generation) {
  const SlotState first = readSlot(files_, 0);
  const SlotState second = readSlot(files_, 1);
  if (first.valid || second.valid) {
    const SlotState& selected = (!second.valid || (first.valid && first.generation >= second.generation))
                                    ? first
                                    : second;
    config = selected.config;
    generation = selected.generation;
    return StoreResult::Ok;
  }
  if (first.ioError || second.ioError) return StoreResult::IoError;
  if (first.present || second.present) return StoreResult::Corrupt;
  return StoreResult::Missing;
}

StoreResult SettingsStore::save(const DeviceConfig& config, std::uint32_t& generation) {
  if (!isCompleteConfig(config)) return StoreResult::InvalidConfig;

  const SlotState first = readSlot(files_, 0);
  const SlotState second = readSlot(files_, 1);
  if (first.ioError || second.ioError) return StoreResult::IoError;

  const std::uint32_t latest = !first.valid ? (second.valid ? second.generation : 0)
                                  : (!second.valid || first.generation >= second.generation
                                         ? first.generation
                                         : second.generation);
  if (latest == std::numeric_limits<std::uint32_t>::max()) {
    return StoreResult::GenerationExhausted;
  }
  const std::uint32_t nextGeneration = latest + 1;
  std::uint8_t target = 0;
  if (first.valid && second.valid) {
    target = first.generation <= second.generation ? 0 : 1;
  } else if (first.valid) {
    target = 1;
  } else if (second.valid) {
    target = 0;
  }

  std::uint8_t record[kSettingsRecordSize]{};
  if (!encodeSettingsRecord(config, nextGeneration, record, sizeof(record))) {
    return StoreResult::InvalidConfig;
  }
  if (!files_.write(target, record, sizeof(record))) return StoreResult::WriteFailed;

  const SlotState verified = readSlot(files_, target);
  if (!verified.valid || verified.generation != nextGeneration) return StoreResult::VerifyFailed;
  std::uint8_t verifiedRecord[kSettingsRecordSize]{};
  if (!encodeSettingsRecord(verified.config, verified.generation, verifiedRecord,
                            sizeof(verifiedRecord)) ||
      std::memcmp(record, verifiedRecord, sizeof(record)) != 0) {
    return StoreResult::VerifyFailed;
  }

  generation = nextGeneration;
  return StoreResult::Ok;
}
