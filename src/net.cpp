#include "net.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

bool httpJson(const char* url, const char* postBody, JsonDocument& filter, JsonDocument& doc) {
  WiFiClientSecure tls;
  tls.setInsecure();  // public timetable data; avoids bricking on certificate rotation
  tls.setHandshakeTimeout(8);  // core default is 120 s: would freeze the display
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(8000);
  http.useHTTP10(true);  // no chunked encoding, so we can parse straight from the stream
  if (!http.begin(tls, url)) return false;
  int code;
  if (postBody) {
    http.addHeader("Content-Type", "application/json");
    code = http.POST(postBody);
  } else {
    code = http.GET();
  }
  bool ok = false;
  if (code == 200) {
    DeserializationError e = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    ok = !e;
    if (e) Serial.printf("json: %s\n", e.c_str());
  } else {
    Serial.printf("http %d %s\n", code, url);
  }
  http.end();
  return ok;
}

String urlEncode(const char* s) {
  static const char* hex = "0123456789ABCDEF";
  String out;
  for (; *s; s++) {
    unsigned char c = *s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += char(c);
    else out += '%', out += hex[c >> 4], out += hex[c & 15];
  }
  return out;
}
