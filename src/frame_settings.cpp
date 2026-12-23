#include "frame_settings.h"

#include <algorithm>

void cyclePhotoSource(FrameSettings& settings) {
  switch (settings.source) {
    case PhotoSource::AllPhotos:
      settings.source = PhotoSource::SelectedAlbums;
      break;
    case PhotoSource::SelectedAlbums:
      settings.source = PhotoSource::AroundSeason;
      break;
    case PhotoSource::AroundSeason:
    default:
      settings.source = PhotoSource::AllPhotos;
      break;
  }
}

bool adjustLookbackYears(FrameSettings& settings, int delta) {
  const auto current = static_cast<std::int64_t>(settings.lookbackYears);
  const auto adjusted = current + static_cast<std::int64_t>(delta);
  const auto bounded = std::clamp(
      adjusted,
      static_cast<std::int64_t>(kMinLookbackYears),
      static_cast<std::int64_t>(kMaxLookbackYears));
  if (bounded == current) return false;
  settings.lookbackYears = static_cast<std::uint16_t>(bounded);
  return true;
}

bool adjustSlideshowSeconds(FrameSettings& settings, int delta) {
  const auto current = static_cast<std::int64_t>(settings.slideshowSeconds);
  const auto adjusted = current + static_cast<std::int64_t>(delta);
  const auto bounded = std::clamp(
      adjusted,
      static_cast<std::int64_t>(kMinSlideshowSeconds),
      static_cast<std::int64_t>(kMaxSlideshowSeconds));
  if (bounded == current) return false;
  settings.slideshowSeconds = static_cast<std::uint16_t>(bounded);
  return true;
}
