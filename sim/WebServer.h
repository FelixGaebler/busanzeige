#pragma once
#include <Arduino.h>
#include <map>

enum HTTPMethod { HTTP_GET, HTTP_POST };

struct SimRequest {
  int fd = -1;
  HTTPMethod method = HTTP_GET;
  std::string path, contentType;
  std::map<std::string, std::string> args;  // query args; the body is "plain"
};

class WebServer {
  using Handler = void (*)();
  std::map<std::pair<std::string, HTTPMethod>, Handler> routes;
  Handler notFound = nullptr;
  SimRequest req;

 public:
  explicit WebServer(int) {}
  void on(const char* path, HTTPMethod m, Handler h) { routes[{path, m}] = h; }
  void onNotFound(Handler h) { notFound = h; }
  void collectHeaders(const char**, int) {}
  void sendHeader(const char*, const char*) {}  // reply() always sends no-store
  void begin();
  void handleClient();
  bool hasArg(const char* k) { return req.args.count(k); }
  String arg(const char* k) { return hasArg(k) ? req.args[k] : std::string(); }
  String header(const char*) { return req.contentType; }  // the firmware only reads Content-Type
  void send(int code, const char* type, const String& body);
  void send_P(int code, const char* type, const char* body) { send(code, type, body); }
};
