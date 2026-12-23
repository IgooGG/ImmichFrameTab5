#include "frame_settings.h"

#include <cassert>

int main() {
  FrameSettings settings;
  assert(settings.source == PhotoSource::AllPhotos);
  assert(settings.lookbackYears == 1);
  assert(settings.slideshowSeconds == 30);
  assert(!settings.sdCacheEnabled);

  cyclePhotoSource(settings);
  assert(settings.source == PhotoSource::SelectedAlbums);
  cyclePhotoSource(settings);
  assert(settings.source == PhotoSource::AroundSeason);
  cyclePhotoSource(settings);
  assert(settings.source == PhotoSource::AllPhotos);

  assert(adjustLookbackYears(settings, -1) == false);
  assert(settings.lookbackYears == 1);
  assert(adjustLookbackYears(settings, 9));
  assert(settings.lookbackYears == 10);
  assert(adjustLookbackYears(settings, 100));
  assert(settings.lookbackYears == kMaxLookbackYears);
  assert(!adjustLookbackYears(settings, 1));

  assert(adjustSlideshowSeconds(settings, -100));
  assert(settings.slideshowSeconds == kMinSlideshowSeconds);
  assert(adjustSlideshowSeconds(settings, 25));
  assert(settings.slideshowSeconds == 30);
  assert(adjustSlideshowSeconds(settings, 10000));
  assert(settings.slideshowSeconds == kMaxSlideshowSeconds);
  assert(!adjustSlideshowSeconds(settings, 1));
}
