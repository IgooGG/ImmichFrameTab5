#include "boot_mode.h"

#include <cassert>

int main() {
  assert(selectBootMode(true) == BootMode::Settings);
  assert(selectBootMode(false) == BootMode::PhotoFrame);
}
