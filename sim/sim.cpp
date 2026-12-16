// Runs the real firmware on the Mac: http://localhost:8032/sim shows the display (click = touch) and the settings page.
// Replaced here: display/touch hardware, WLAN, NVS, OTA. Everything else is the code from src/.
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <arpa/inet.h>
#include <curl/curl.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>
#include <atomic>
#include <chrono>
#include <deque>
#include <fstream>
#include <mutex>
#include <thread>
#include "display.h"
#include "ota.h"
#include "touch.h"

void setup();
void loop();

SimSerial Serial;
SimEsp ESP;
SimWifi WiFi;

static char** args;
static std::atomic<bool> online{true}, webUp{false};
static std::atomic<int> backlight{255}, touchAt{-1};
static std::mutex queueLock;
static std::deque<SimRequest> queue;  // requests waiting for the firmware's handleClient()

// --- time, restart ---
uint32_t millis() {
  static const auto start = std::chrono::steady_clock::now();
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
}
void delay(uint32_t ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
void configTzTime(const char* tz, const char*) { setenv("TZ", tz, 1), tzset(); }
void ledcWrite(int, int duty) { backlight = duty; }
void SimEsp::restart() {
  Serial.println("--- Neustart ---");
  execv(args[0], args);
  perror("execv");
  exit(1);
}

// --- WLAN ---
int SimWifi::status() { return online && !ssid.empty() ? WL_CONNECTED : WL_DISCONNECTED; }
static const char* NETS[] = {"Simulator (offen)", "Simulator mit Passwort", "Nachbar"};
int SimWifi::scanNetworks() { return delay(500), online ? 3 : 0; }
String SimWifi::SSID(int i) { return NETS[i]; }

// --- touch ---
void touchBegin() {}
bool touchGet(int& x, int& y) {
  int t = touchAt.exchange(-1);
  if (t < 0) return false;
  x = t % 320, y = t / 320;
  return true;
}

// --- NVS ---
static const char* NVS_FILE = ".pio/sim-nvs.json";
static JsonDocument& nvs() {
  static JsonDocument d;
  static bool loaded = false;
  if (!loaded) {
    std::ifstream f(NVS_FILE);
    if (f) deserializeJson(d, f);
    loaded = true;
  }
  return d;
}
static void nvsSave() {
  std::ofstream f(NVS_FILE);
  serializeJson(nvs(), f);
}
void Preferences::clear() { nvs().remove(ns), nvsSave(); }
bool Preferences::isKey(const char* k) { return !nvs()[ns][k].isNull(); }
String Preferences::getString(const char* k, const char* def) { return nvs()[ns][k] | def; }
size_t Preferences::getString(const char* k, char* buf, size_t len) { return snprintf(buf, len, "%s", nvs()[ns][k] | ""); }
size_t Preferences::putString(const char* k, const char* v) { return nvs()[ns][k] = std::string(v), nvsSave(), strlen(v); }
int Preferences::getInt(const char* k, int def) { return nvs()[ns][k] | def; }
void Preferences::putInt(const char* k, int v) { nvs()[ns][k] = v, nvsSave(); }

// --- OTA: not simulated, always "up to date" ---
static OtaStatus ota = {OtaState::IDLE, "", ""};
void otaBootCheck() {}
bool otaAfterUpdate() { return false; }
void otaMarkHealthy() {}
const OtaStatus& otaStatus() { return ota; }
void otaRequestCheck() { ota = {OtaState::UP_TO_DATE, FW_VERSION, ""}; }
bool otaLoop(bool) { return false; }
const char* otaStateName(OtaState s) { return s == OtaState::UP_TO_DATE ? "up_to_date" : "idle"; }

// --- outgoing HTTP ---
int HTTPClient::request(const char* post) {
  if (!online) return -1;
  std::string out;
  long code = -1;
  CURL* c = curl_easy_init();
  curl_slist* h = header.empty() ? nullptr : curl_slist_append(nullptr, header.c_str());
  curl_easy_setopt(c, CURLOPT_URL, url.c_str());
  curl_easy_setopt(c, CURLOPT_HTTPHEADER, h);
  if (post) curl_easy_setopt(c, CURLOPT_POSTFIELDS, post);
  curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, connectMs);
  curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, connectMs + timeoutMs);
  curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
  curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* o) {
    static_cast<std::string*>(o)->append(p, s * n);
    return s * n;
  });
  CURLcode r = curl_easy_perform(c);
  if (r == CURLE_OK) curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
  else Serial.printf("curl: %s\n", curl_easy_strerror(r));
  curl_slist_free_all(h);
  curl_easy_cleanup(c);
  body = std::istringstream(out);
  return code;
}

// --- incoming HTTP ---
static const char* SIM_PAGE = R"html(<!doctype html><html lang="de"><meta charset="utf-8"><title>Busanzeige Simulator</title>
<style>body{font:15px system-ui;margin:24px;display:flex;gap:32px;flex-wrap:wrap;background:#ddd;color:#222}
#frame{width:640px;padding:24px;background:#222;border-radius:12px}canvas{display:block;width:640px;height:480px;image-rendering:pixelated;cursor:pointer;background:#000}
iframe{width:420px;height:800px;border:0;border-radius:12px;background:#fff}p{max-width:640px}</style>
<div><div id="frame"><canvas id="c" width="320" height="240"></canvas></div>
<p><label><input type="checkbox" id="w" checked> WLAN verfügbar</label> · <a href="/dev" target="f">/dev</a> · <a href="/" target="f">Einstellungen</a></p>
<p id="s">Klick auf den Bildschirm = Touch.</p></div><iframe name="f" src="/" title="Weboberfläche"></iframe>
<script>
const c=document.getElementById('c'),g=c.getContext('2d'),im=g.createImageData(320,240),s=document.getElementById('s'),w=document.getElementById('w');
async function draw(){
  try{
    const r=await fetch('/sim/fb'),p=new Uint16Array(await r.arrayBuffer());
    for(let i=0;i<p.length;i++){const v=p[i];im.data.set([(v>>11)*255/31,(v>>5&63)*255/63,(v&31)*255/31,255],i*4)}
    g.putImageData(im,0,0);
    c.style.filter='brightness('+(0.35+0.65*r.headers.get('X-Backlight')/255)+')';
    w.checked=r.headers.get('X-Online')==='1';
    s.textContent='Klick auf den Bildschirm = Touch.';
  }catch(e){s.textContent='Simulator läuft nicht.'}
  setTimeout(draw,200);
}
c.onpointerdown=e=>fetch('/sim/touch?x='+Math.floor(e.offsetX/2)+'&y='+Math.floor(e.offsetY/2),{method:'POST'});
w.onchange=()=>fetch('/sim/wifi?on='+(w.checked?1:0),{method:'POST'});
draw();
</script></html>)html";

static void reply(int fd, int code, const char* type, const std::string& body, const std::string& extra = "") {
  std::string out = "HTTP/1.1 " + std::to_string(code) + " -\r\nContent-Type: " + type + "\r\nContent-Length: " +
                    std::to_string(body.size()) + "\r\nCache-Control: no-store\r\nConnection: close\r\n" + extra + "\r\n" + body;
  for (size_t n = 0; n < out.size();) {
    ssize_t k = write(fd, out.data() + n, out.size() - n);
    if (k <= 0) break;
    n += k;
  }
  close(fd);
}

static std::string urlDecode(const std::string& s) {
  std::string out;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '%' && i + 2 < s.size()) out += char(strtol(s.substr(i + 1, 2).c_str(), nullptr, 16)), i += 2;
    else out += s[i] == '+' ? ' ' : s[i];
  }
  return out;
}

static bool readRequest(SimRequest& r) {
  timeval tv{5, 0};  // browsers open spare connections that never send anything
  setsockopt(r.fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  std::string in;
  char buf[4096];
  size_t end = std::string::npos, len = 0;
  while (end == std::string::npos || in.size() < end + 4 + len) {
    ssize_t n = read(r.fd, buf, sizeof buf);
    if (n <= 0 || in.size() > 100000) return false;
    in.append(buf, n);
    if (end != std::string::npos || (end = in.find("\r\n\r\n")) == std::string::npos) continue;
    std::istringstream head(in.substr(0, end));
    std::string line, method, target;
    head >> method >> target;
    r.method = method == "POST" ? HTTP_POST : HTTP_GET;
    while (std::getline(head, line)) {
      size_t colon = line.find(": ");
      if (colon == std::string::npos) continue;
      std::string v = line.substr(colon + 2);
      if (!strncasecmp(line.c_str(), "Content-Length:", 15)) len = strtoul(v.c_str(), nullptr, 10);
      if (!strncasecmp(line.c_str(), "Content-Type:", 13)) r.contentType = v;
    }
    size_t q = target.find('?');
    r.path = target.substr(0, q);
    std::istringstream query(q == std::string::npos ? "" : target.substr(q + 1));
    while (std::getline(query, line, '&')) {
      size_t eq = line.find('=');
      r.args[urlDecode(line.substr(0, eq))] = eq == std::string::npos ? "" : urlDecode(line.substr(eq + 1));
    }
  }
  r.args["plain"] = in.substr(end + 4, len);
  return true;
}

static void handleConnection(int fd) {
  SimRequest r;
  r.fd = fd;
  if (!readRequest(r)) return void(close(fd));
  auto num = [&](const char* k, int hi) { return constrain(atoi(r.args[k].c_str()), 0, hi); };
  if (r.path == "/sim") return reply(fd, 200, "text/html; charset=utf-8", SIM_PAGE);
  if (r.path == "/sim/fb") {
    std::vector<uint16_t> px = tft.px;
    if (!tft.inverted)  // like our current boards: the panel shows a negative unless "Farben umkehren" is on
      for (uint16_t& p : px) p = ~p;
    return reply(fd, 200, "application/octet-stream", std::string(reinterpret_cast<char*>(px.data()), px.size() * 2),
                 "X-Backlight: " + std::to_string(backlight) + "\r\nX-Online: " + (online ? "1" : "0") + "\r\n");
  }
  if (r.path == "/sim/touch" && r.method == HTTP_POST) return touchAt = num("y", 239) * 320 + num("x", 319), reply(fd, 204, "text/plain", "");
  if (r.path == "/sim/wifi" && r.method == HTTP_POST) return online = num("on", 1), reply(fd, 204, "text/plain", "");
  if (!webUp)  // the firmware starts its web server only once it is connected
    return reply(fd, 503, "text/html; charset=utf-8", "<meta http-equiv=refresh content=1><p>Noch nicht im WLAN. Links ein Netzwerk antippen.");
  std::lock_guard<std::mutex> l(queueLock);
  queue.push_back(r);
}

void WebServer::begin() { webUp = true; }
void WebServer::handleClient() {
  {
    std::lock_guard<std::mutex> l(queueLock);
    if (queue.empty()) return;
    req = queue.front();
    queue.pop_front();
  }
  auto it = routes.find({req.path, req.method});
  it != routes.end() ? it->second() : notFound();
}
void WebServer::send(int code, const char* type, const String& body) { reply(req.fd, code, type, body); }

int main(int, char** argv) {
  args = argv;
  signal(SIGPIPE, SIG_IGN);  // browser closed the tab mid-response
  curl_global_init(CURL_GLOBAL_DEFAULT);
  int s = socket(AF_INET, SOCK_STREAM, 0), yes = 1;
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  fcntl(s, F_SETFD, FD_CLOEXEC);  // frees the port when ESP.restart() re-executes the program
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons(8032);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // only this Mac
  if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) || listen(s, 16)) return perror("Port 8032"), 1;
  std::thread([s] {
    for (;;) {
      int fd = accept(s, nullptr, nullptr);
      if (fd >= 0) std::thread(handleConnection, fd).detach();
    }
  }).detach();
  Serial.println("Simulator: http://localhost:8032/sim  (beenden: Strg+C)");
  setup();
  for (;;) loop(), delay(5);
}
