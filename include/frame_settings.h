#pragma once

#include <cstdint>

enum class PhotoSource : std::uint8_t {
  AllPhotos = 0,
  SelectedAlbums = 1,
  AroundSeason = 2,
};

constexpr std::uint16_t kMinLookbackYears = 1;
constexpr std::uint16_t kMaxLookbackYears = 50;
constexpr std::uint16_t kMinSlideshowSeconds = 5;
constexpr std::uint16_t kMaxSlideshowSeconds = 3600;

struct FrameSettings {
  PhotoSource source = PhotoSource::AllPhotos;
  std::uint16_t lookbackYears = kMinLookbackYears;
  std::uint16_t slideshowSeconds = 30;
  bool sdCacheEnabled = false;
};

void cyclePhotoSource(FrameSettings& settings);
bool adjustLookbackYears(FrameSettings& settings, int delta);
bool adjustSlideshowSeconds(FrameSettings& settings, int delta);
