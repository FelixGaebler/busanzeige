#pragma once
#include <Arduino.h>
#include <sstream>
#include "WiFiClientSecure.h"

// Real requests to the real providers, via the system's libcurl or WinHTTP.
class HTTPClient {
  std::string url, header;
  std::istringstream body;
  long connectMs = 5000, timeoutMs = 8000;
  int request(const char* post);

 public:
  void setConnectTimeout(int ms) { connectMs = ms; }
  void setTimeout(int ms) { timeoutMs = ms; }
  void useHTTP10(bool) {}
  bool begin(WiFiClientSecure&, const char* u) { return url = u, true; }
  void addHeader(const char* k, const char* v) { header = std::string(k) + ": " + v; }
  int GET() { return request(nullptr); }
  int POST(const char* b) { return request(b); }
  std::istream& getStream() { return body; }
  void end() {}
};
