#pragma once
#include <cstdint>
#include <ctime>

// Who catches the vehicle. Usually somebody ordinary; if you'd rather be surprised, read no further.
enum Guest : uint8_t { PERSON, CAT, DUCK, PENGUIN, ALIEN, GHOST, BUNNY, SANTA, GUESTS };
Guest guestFor(uint32_t seed, const tm& local);
const char* const* guestRows(Guest g, int frame);  // MAN_H rows of MAN_W letters, see manRow() in vehicles.h
uint32_t guestColor(Guest g, char part);           // part = 'h', 's', 'c' or 'p'
