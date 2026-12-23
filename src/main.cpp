#include <M5Unified.h>
#include "boot_mode.h"
#include "settings_store.h"
#include "spiffs_settings_files.h"

namespace {
constexpr int kSettingsStrapPin = 16;  // M-Bus G16; jumper to GND at boot.
BootMode mode = BootMode::PhotoFrame;
SpiffsSettingsFiles settingsFiles;
SettingsStore settingsStore(settingsFiles);
DeviceConfig savedConfig{};
StoreResult settingsLoadResult = StoreResult::Missing;
std::uint32_t settingsGeneration = 0;

void drawModeScreen() {
  auto& display = M5.Display;
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  display.setTextDatum(middle_center);
  display.setTextSize(3);
  display.drawString("ImmichFrameTab5", display.width() / 2, 70);
  display.setTextSize(2);

  if (mode == BootMode::FirstBootSetup) {
    display.setTextColor(TFT_CYAN, TFT_BLACK);
    display.drawString("FIRST-RUN SETUP", display.width() / 2, 170);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("Guided touchscreen setup is next", display.width() / 2, 225);
    if (settingsLoadResult == StoreResult::IoError) {
      display.drawString("Internal settings storage unavailable", display.width() / 2, 280);
    } else if (settingsLoadResult == StoreResult::Corrupt) {
      display.drawString("Saved settings need recovery", display.width() / 2, 280);
    } else {
      display.drawString("No saved configuration is available", display.width() / 2, 280);
    }
  } else if (mode == BootMode::Settings) {
    display.setTextColor(TFT_CYAN, TFT_BLACK);
    display.drawString("SETTINGS MODE", display.width() / 2, 170);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("Touchscreen setup UI is next", display.width() / 2, 225);
    display.drawString("Remove G16 jumper and reboot for frame mode", display.width() / 2, 280);
  } else {
    display.setTextColor(TFT_CYAN, TFT_BLACK);
    display.drawString("PHOTO FRAME MODE", display.width() / 2, 170);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("Immich connection is not implemented yet", display.width() / 2, 225);
    display.drawString("To enter setup: power off, connect G16 to GND", display.width() / 2, 280);
  }
}
}  // namespace

void setup() {
  pinMode(kSettingsStrapPin, INPUT_PULLUP);
  delay(20);
  const bool strapGrounded = digitalRead(kSettingsStrapPin) == LOW;

  auto config = M5.config();
  M5.begin(config);
  M5.Display.setRotation(1);

  if (settingsFiles.begin()) {
    settingsLoadResult = settingsStore.load(savedConfig, settingsGeneration);
  } else {
    settingsLoadResult = StoreResult::IoError;
  }
  const bool hasStoredConfig = settingsLoadResult == StoreResult::Ok;
  mode = selectBootMode(hasStoredConfig, strapGrounded);
  drawModeScreen();

  Serial.begin(115200);
  const char* modeName = mode == BootMode::FirstBootSetup
                             ? "FIRST_RUN_SETUP"
                             : (mode == BootMode::Settings ? "SETTINGS" : "PHOTO_FRAME");
  Serial.printf("BOOT_MODE=%s STORAGE=%s\n", modeName,
                settingsLoadResult == StoreResult::Ok ? "READY" : "NEEDS_SETUP_OR_REPAIR");
}

void loop() {
  M5.update();
  delay(20);
}
