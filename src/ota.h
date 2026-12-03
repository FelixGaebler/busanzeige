#pragma once
#ifndef FW_VERSION
#define FW_VERSION "0.0.0-dev"
#endif

enum class OtaState { IDLE, CHECKING, UP_TO_DATE, AVAILABLE, INSTALLING, FAILED };
struct OtaStatus {
  OtaState state;
  char latest[16];
  char error[48];
};

void otaBootCheck();    // first thing in setup(): after an OTA install, 3 unhealthy boots -> previous version
void otaMarkHealthy();  // call once the new version proved itself (first good fetch / wifi setup shown)
const OtaStatus& otaStatus();
void otaRequestCheck();  // check + install if newer, done in otaLoop()
void otaLoop(bool clockReady);
const char* otaStateName(OtaState s);
