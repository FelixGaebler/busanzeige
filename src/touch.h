#pragma once
void touchBegin();
bool touchGet(int& x, int& y);  // screen coords 0..319 / 0..239; true once per press (debounced)
