#pragma once
#include <ArduinoJson.h>
// HTTPS GET (postBody == nullptr) or JSON POST; parses the response through filter. false on any error.
bool httpJson(const char* url, const char* postBody, JsonDocument& filter, JsonDocument& doc);
String urlEncode(const char* s);
