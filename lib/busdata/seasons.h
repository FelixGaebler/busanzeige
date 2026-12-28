#pragma once
#include <ctime>

// Things that happen now and then. If you'd rather be surprised, read no further.

enum class Show { NONE, SLEIGH, NEW_YEAR };
Show showAt(const tm& local);   // starts at this moment
Show showFor(const tm& local);  // fits the season best, for the secret sign
int secondsToMidnight(const tm& local);  // of New Year's Eve, only in its last ten seconds; else 0
int newYear(const tm& local);   // the year to greet from Dec 31 to Jan 6, else 0
bool isSnowy(const tm& local);  // Dec 23 to Jan 11: snow in the title bar
