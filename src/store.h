#pragma once
#include "settings.h"
bool loadSettings(Settings& s);  // false if nothing was ever saved
bool saveSettings(const Settings& s);
