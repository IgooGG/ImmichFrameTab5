#include "boot_mode.h"

BootMode selectBootMode(bool hasStoredConfig, bool strapGrounded) {
  if (!hasStoredConfig) {
    return BootMode::FirstBootSetup;
  }
  return strapGrounded ? BootMode::Settings : BootMode::PhotoFrame;
}
