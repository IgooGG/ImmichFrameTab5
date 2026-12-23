# ImmichFrameTab5

A new native M5Stack Tab5 photo-frame firmware inspired by ImmichFrame. This is not a port of ImmichFrame's .NET/web application.

## Current milestone

The boot selector now starts first-run setup when no valid saved configuration is found, regardless of the G16 strap; after configuration exists, grounding M-Bus **G16 (GPIO16) to GND before power-on** selects settings mode, and no jumper selects photo-frame mode. Host tests cover this decision. The versioned settings store is implemented with two checksummed SPIFFS slots, but the touchscreen wizard and photo frame are still stubs; Wi-Fi onboarding, Immich API access, photo rendering, SD cache, and SD formatting remain unimplemented. This firmware has not been flashed or physically tested.

## Persistence safety gate

The pinned Arduino-ESP32 3.2.1 startup erases the entire default NVS partition if `nvs_flash_init()` returns `ESP_ERR_NVS_NO_FREE_PAGES` or `ESP_ERR_NVS_NEW_VERSION_FOUND` ([upstream source](https://github.com/espressif/arduino-esp32/blob/3.2.1/cores/esp32/esp32-hal-misc.c#L291-L307)). Its `EEPROM` library is NVS-backed too. This project avoids app-level NVS writes by using SPIFFS, but that does **not** disable Arduino's automatic NVS recovery erase. The risk must be mitigated before any physical first-run test or firmware flash.

A read-only inspection of the connected Tab5's partition table found an existing 8 MiB SPIFFS partition labelled `assets`. `partitions.csv` mirrors that live table, and the generated build table was compared byte-for-byte with the live table payload. The settings store writes two application-owned records to that existing partition, mount calls disable format-on-failure, each record is versioned and CRC32-checked, and a save writes the older/inactive slot then reopens and verifies it. A torn or corrupt newest slot leaves the previous valid record available. The filesystem adapter and on-device persistence are build-verified only; they have not been run on the Tab5. Wi-Fi passwords and Immich API keys are not hardware-encrypted by this record format; never claim at-rest confidentiality without checking flash-encryption state. No device data was changed.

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
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude \
  test/settings_store_test.cpp src/settings_store.cpp src/frame_settings.cpp -o .settings-store-test
./.settings-store-test
```

The boot strap must be verified on the actual board before relying on it. Use a removable jumper to ground G16; do not connect G16 to a power rail. This milestone has not been physically flashed or tested.

## Planned direction

- On first boot (no valid saved config), automatically start a guided touchscreen setup: connect Wi-Fi, enter the Immich server URL and API key, test the connection, choose a photo source/settings, and save. Later boots use photo-frame mode; G16 still opens settings. Keep the wizard resumable and never print credentials to serial/logs.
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
