#pragma once
void wifiSetupStart();    // scan + show list
bool wifiSetupLoop();     // true once connected (credentials saved)
void wifiConnectSaved();  // WiFi.begin with stored credentials (non-blocking)
bool wifiHasSaved();
const char* wifiSavedSsid();
