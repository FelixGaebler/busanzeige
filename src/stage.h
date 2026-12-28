#pragma once
#include "display.h"

// Brings the screen from one board to the next: a vehicle takes each departure away that is over, then the others move up.
void stageShow(Board next, const Departure* all, int allCount, bool animate);  // while something moves: nothing, show it again later
bool stageLoop();  // paints the next picture; true = just finished, show the current board now
bool stageBusy();  // something moves: no slow requests now
void stageStop();  // something else takes the screen
void stageSurprise();  // somebody found the secret sign
