#include "spiffs_settings_files.h"

#include <SPIFFS.h>

namespace {
constexpr char kSlotPaths[2][29] = {"/immichframe-settings.0", "/immichframe-settings.1"};
constexpr std::uint8_t kMaxOpenFiles = 4;
constexpr char kMountPath[] = "/assets";
constexpr char kPartitionLabel[] = "assets";
}  // namespace

bool SpiffsSettingsFiles::begin() {
  if (mounted_) return true;
  mounted_ = SPIFFS.begin(false, kMountPath, kMaxOpenFiles, kPartitionLabel);
  return mounted_;
}

FileReadResult SpiffsSettingsFiles::read(std::uint8_t slot, std::uint8_t* output,
                                         std::size_t capacity, std::size_t& bytesRead) {
  bytesRead = 0;
  if (!mounted_ || slot >= 2 || output == nullptr) return FileReadResult::IoError;
  const char* path = kSlotPaths[slot];
  if (!SPIFFS.exists(path)) return FileReadResult::Missing;

  File file = SPIFFS.open(path, FILE_READ);
  if (!file) return FileReadResult::IoError;
  const std::size_t size = file.size();
  if (size > capacity) {
    file.close();
    return FileReadResult::TooLarge;
  }
  bytesRead = file.read(output, size);
  file.close();
  return bytesRead == size ? FileReadResult::Ok : FileReadResult::IoError;
}

bool SpiffsSettingsFiles::write(std::uint8_t slot, const std::uint8_t* input,
                                std::size_t size) {
  if (!mounted_ || slot >= 2 || input == nullptr || size != kSettingsRecordSize) return false;
  File file = SPIFFS.open(kSlotPaths[slot], FILE_WRITE);
  if (!file) return false;
  const std::size_t written = file.write(input, size);
  file.flush();
  file.close();
  return written == size;
}
