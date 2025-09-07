#pragma once

#include "indicators/VolumeProfile.h"
#include <vector>
#include <map>

extern std::vector<VolumeProfileData> g_volumeProfiles;

void CalculateVolumeProfile();
void DrawVolumeProfile(Gdiplus::Graphics& g, const RECT& chartRect);