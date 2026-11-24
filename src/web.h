#pragma once
#include "settings.h"
void webBegin(Settings& live, volatile bool& refreshNow);  // sets refreshNow after a save
void webLoop();
