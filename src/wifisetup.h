#pragma once
enum : int { SETUP_NONE, SETUP_CONNECTED, SETUP_BACK };
void wifiSetupStart(bool manual);  // manual = user came from "WLAN ändern": no auto-return, shows "Zurück"
int wifiSetupLoop();               // SETUP_*
void wifiConnectSaved();  // WiFi.begin with stored credentials (non-blocking)
bool wifiHasSaved();
void wifiForget();  // erase our and the SDK's stored credentials
const char* wifiSavedSsid();
