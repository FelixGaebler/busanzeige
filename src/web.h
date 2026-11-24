#pragma once
#include "settings.h"
void webBegin(Settings& live, volatile bool& refreshNow, volatile bool& changed);  // sets both after a save
void webLoop();
