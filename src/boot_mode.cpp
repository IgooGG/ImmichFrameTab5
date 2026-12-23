#include "boot_mode.h"

BootMode selectBootMode(bool strapGrounded) {
  return strapGrounded ? BootMode::Settings : BootMode::PhotoFrame;
}
