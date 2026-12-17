#include "store.h"
#include <Preferences.h>

bool loadSettings(Settings& s) {
  s = Settings{};
  Preferences p;
  p.begin("bus", true);
  String json = p.getString("cfg", "");
  p.end();
  if (!json.isEmpty()) settingsFromJson(json.c_str(), s);
#ifdef TEST_STOP
  if (s.count == 0)
    settingsFromJson(R"({"stops":[{"lid":"A=1@O=Kiel Dreiecksplatz@X=10131760@Y=54330030@U=100@L=9049014@p=1795480193@","name":"Kiel Dreiecksplatz","lines":[]}]})", s);
#endif
  return !json.isEmpty();
}

bool saveSettings(const Settings& s) {
  static char buf[SETTINGS_JSON_LEN];
  size_t n = settingsToJson(s, buf, sizeof buf);
  if (!n || n >= sizeof buf - 1) return false;
  Preferences p;
  p.begin("bus", false);
  bool ok = p.putString("cfg", buf) > 0;
  p.end();
  return ok;
}
