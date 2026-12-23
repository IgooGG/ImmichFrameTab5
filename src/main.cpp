#include <M5Unified.h>
#include "boot_mode.h"

namespace {
constexpr int kSettingsStrapPin = 16;  // M-Bus G16; jumper to GND at boot.
BootMode mode = BootMode::PhotoFrame;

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
    display.drawString("Guided touchscreen setup is planned", display.width() / 2, 225);
    display.drawString("No saved configuration is available", display.width() / 2, 280);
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
    display.drawString("To enter setup: power off, connect G16 to GND, reboot", display.width() / 2, 280);
  }
}
}  // namespace

void setup() {
  // The unconnected strap is pulled high; grounding G16 selects settings mode.
  pinMode(kSettingsStrapPin, INPUT_PULLUP);
  delay(20);
  // Placeholder until the guarded SPIFFS settings store is connected.
  constexpr bool hasStoredConfig = false;
  mode = selectBootMode(hasStoredConfig, digitalRead(kSettingsStrapPin) == LOW);

  auto config = M5.config();
  M5.begin(config);
  M5.Display.setRotation(1);
  drawModeScreen();
  Serial.begin(115200);
  const char* modeName = mode == BootMode::FirstBootSetup
                             ? "FIRST_RUN_SETUP"
                             : (mode == BootMode::Settings ? "SETTINGS" : "PHOTO_FRAME");
  Serial.printf("BOOT_MODE=%s\n", modeName);
}

void loop() {
  M5.update();
  delay(20);
}
