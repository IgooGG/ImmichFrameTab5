# ImmichFrameTab5

A new native M5Stack Tab5 photo-frame firmware inspired by ImmichFrame. This is not a port of ImmichFrame's .NET/web application.

## Current milestone

The first firmware slice selects a boot screen from the M-Bus strap and draws it on the Tab5 display:

- No jumper: normal/photo-frame mode.
- Connect M-Bus **G16 (GPIO16) to GND before power-on**: settings mode.
- Remove the jumper and reboot to return to normal mode.

The settings screen is currently a mode-identification stub. A pure settings model for photo source, lookback, slideshow interval, and the SD-cache default now has host tests, but it is not wired into the UI or persistent storage. Wi-Fi setup, Immich authentication/API, photo rendering, SD cache, and SD formatting are not implemented yet. Do not treat this build as a usable photo frame or flash it over another project without checking the device and preserving its current firmware.

## Persistence safety gate

The pinned Arduino-ESP32 3.2.1 startup code automatically erases the entire default NVS partition if `nvs_flash_init()` returns `ESP_ERR_NVS_NO_FREE_PAGES` or `ESP_ERR_NVS_NEW_VERSION_FOUND` ([upstream source](https://github.com/espressif/arduino-esp32/blob/3.2.1/cores/esp32/esp32-hal-misc.c#L291-L307)). Do not add `Preferences`-based settings until this behavior has a safe mitigation; otherwise startup could erase unrelated NVS data. Keep settings model logic independent and surface future storage errors rather than silently clearing state.

## Build

This project uses the Tab5 build platform and pinned M5Stack library commits used by the existing Tab5 Robot project. Build from this directory so PlatformIO keeps this project's artifacts isolated:

```sh
PLATFORMIO_BUILD_DIR="$PWD/.pio-build" /opt/tab5robot1/firmware/.venv/bin/pio run -e tab5
```

Host boot-selection test:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude \
  test/boot_mode_test.cpp src/boot_mode.cpp -o .boot-mode-test
./.boot-mode-test
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude \
  test/frame_settings_test.cpp src/frame_settings.cpp -o .frame-settings-test
./.frame-settings-test
```

The boot strap must be verified on the actual board before relying on it. Use a removable jumper to ground G16; do not connect G16 to a power rail. This milestone has not been physically flashed or tested.

## Planned direction

- Touchscreen settings mode for Wi-Fi, Immich URL/token, photo source, date/season lookback, slideshow, and SD cache options.
- Select all photos, one or multiple albums, or photos from a configurable month/season window from 1, 10, or another number of years ago.
- SD cache disabled by default; when enabled, inspect free space and cache selected display-sized photos up to a safe configured limit.
- Separate “clear managed cache” from whole-card formatting; format requires an explicit on-device confirmation and card identity/capacity checks.
- Optional private preconfigured build inputs, without committing secrets or publishing secret-bearing firmware artifacts.

## Later features (deferred)

- A configurable night schedule that turns the display/backlight off and restores it on schedule. Explore a local schedule and Home Assistant-driven control; verify the Tab5's actual display power behavior before promising a true panel-off state.
- A small corner clock, synchronized through NTP when online and using the Tab5 RTC as the offline time source; define timezone and clock-validity behavior during implementation.
- Optional Home Assistant integration for night-mode control/status, using a narrowly scoped local protocol selected after checking Tab5 and Home Assistant support. Never embed HA credentials in public source or artifacts.
- Possible Home Assistant Assist/AI voice interaction using the Tab5 microphone and speaker. This is a separate later project: first verify the audio hardware path, then agree on wake/activation and privacy behavior. Do not assume always-listening microphone behavior.
- GitHub Actions for host tests and firmware compilation can be added once the build is stable. CI should use non-secret defaults and must not publish credential-bearing binaries.

Implementation details will be added only after the relevant firmware/API behavior is tested against current Immich and Tab5 capabilities.
