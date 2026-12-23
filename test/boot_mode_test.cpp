#include "boot_mode.h"

#include <cassert>

int main() {
  assert(selectBootMode(false, false) == BootMode::FirstBootSetup);
  assert(selectBootMode(false, true) == BootMode::FirstBootSetup);
  assert(selectBootMode(true, true) == BootMode::Settings);
  assert(selectBootMode(true, false) == BootMode::PhotoFrame);
}
