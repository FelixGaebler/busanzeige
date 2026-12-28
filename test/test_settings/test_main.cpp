#include <unity.h>
#include <cstring>
#include <string>
#include "settings.h"

void setUp() {}
void tearDown() {}

static char buf[4096];

void test_roundtrip() {
  Settings s{};
  s.count = 2;
  strcpy(s.stops[0].lid, "A=1@O=Kiel Dreiecksplatz@L=9049014@");
  strcpy(s.stops[0].name, "Kiel Dreiecksplatz");
  strcpy(s.stops[0].lines, "81,62");
  strcpy(s.stops[1].lid, "A=1@O=Kiel Reventloubrücke@");
  strcpy(s.stops[1].name, "Reventloubrücke");
  TEST_ASSERT_TRUE(settingsToJson(s, buf, sizeof buf) > 0);
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(buf, r));
  TEST_ASSERT_EQUAL(2, r.count);
  TEST_ASSERT_EQUAL_STRING(s.stops[0].lid, r.stops[0].lid);
  TEST_ASSERT_EQUAL_STRING("Kiel Dreiecksplatz", r.stops[0].name);
  TEST_ASSERT_EQUAL_STRING("81,62", r.stops[0].lines);
  TEST_ASSERT_EQUAL_STRING("Reventloubrücke", r.stops[1].name);
}
void test_emptyLines() {
  Settings s{};
  s.count = 1;
  strcpy(s.stops[0].lid, "x");
  settingsToJson(s, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"lines\":[]"));
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"lid":"x","name":"n","lines":[]}]})", r));
  TEST_ASSERT_EQUAL_STRING("", r.stops[0].lines);
}
void test_maxStops() {
  std::string j = "{\"stops\":[";
  for (int i = 0; i < 6; i++) j += std::string(i ? "," : "") + "{\"lid\":\"l" + std::to_string(i) + "\",\"name\":\"n\",\"lines\":[]}";
  j += "]}";
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(j.c_str(), r));
  TEST_ASSERT_EQUAL(MAX_STOPS, r.count);
}
void test_truncate() {
  std::string j = "{\"stops\":[{\"lid\":\"" + std::string(300, 'L') + "\",\"name\":\"" + std::string(200, 'N') + "\",\"lines\":[]}]}";
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(j.c_str(), r));
  TEST_ASSERT_TRUE(strlen(r.stops[0].name) <= 47);
  TEST_ASSERT_TRUE(strlen(r.stops[0].lid) <= 127);
}
void test_tooManyLines() {
  std::string j = "{\"stops\":[{\"lid\":\"x\",\"name\":\"n\",\"lines\":[";
  for (int i = 0; i < 100; i++) j += std::string(i ? "," : "") + "\"" + std::to_string(100 + i) + "\"";
  j += "]}]}";
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(j.c_str(), r));
  const char* l = r.stops[0].lines;
  size_t n = strlen(l);
  TEST_ASSERT_TRUE(n < sizeof r.stops[0].lines && n > 0);
  TEST_ASSERT_NOT_EQUAL(',', l[n - 1]);
  TEST_ASSERT_EQUAL(0, (n + 1) % 4);  // only whole 3-digit entries "100,101,..."
}
void test_fullSettingsFit() {  // everything ticked at 4 stops survives saving and fits the buffer
  Settings s{};
  s.count = MAX_STOPS;
  for (Stop& st : s.stops) {
    memset(st.lid, 'x', sizeof st.lid - 1);
    memset(st.name, 'n', sizeof st.name - 1);
    for (size_t i = 0; i < sizeof st.lines - 1; i++) st.lines[i] = i % 2 ? ',' : '1';
  }
  for (Stop& st : s.stops) st.walk = MAX_WALK;
  memset(s.hide, 'h', sizeof s.hide - 1);
  TEST_ASSERT_TRUE(settingsToJson(s, buf, sizeof buf) < size_t(SETTINGS_JSON_LEN) - 1);
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(buf, r));
  TEST_ASSERT_EQUAL_STRING(s.stops[3].lines, r.stops[3].lines);
}
void test_direction() {  // also on the longest possible line name
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"lid":"x","lines":["81","SEV RB73 12>H"]}]})", r));
  TEST_ASSERT_EQUAL_STRING("81,SEV RB73 12>H", r.stops[0].lines);
}
void test_walk() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"lid":"a","walk":7},{"lid":"b"},{"lid":"c","walk":-3},{"lid":"d","walk":500}]})", r));
  TEST_ASSERT_EQUAL(7, r.stops[0].walk);
  TEST_ASSERT_EQUAL(0, r.stops[1].walk);  // old saved settings
  TEST_ASSERT_EQUAL(0, r.stops[2].walk);
  TEST_ASSERT_EQUAL(MAX_WALK, r.stops[3].walk);
  settingsToJson(r, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"walk\":7"));
}
void test_animate() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[]})", r));  // old saved settings
  TEST_ASSERT_TRUE(r.animate);
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"animate":false})", r));
  TEST_ASSERT_FALSE(r.animate);
  settingsToJson(r, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"animate\":false"));
}
void test_brokenJson() {
  Settings r{};
  r.count = 3;
  TEST_ASSERT_FALSE(settingsFromJson("{oops", r));
  TEST_ASSERT_EQUAL(3, r.count);
}
void test_missingLid() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"name":"a"},{"lid":"b","name":"b"}]})", r));
  TEST_ASSERT_EQUAL(1, r.count);
  TEST_ASSERT_EQUAL_STRING("b", r.stops[0].lid);
}
void test_utf8Truncate() {
  std::string name = std::string(46, 'a') + "ü";  // ü would straddle byte 47
  std::string j = "{\"stops\":[{\"lid\":\"x\",\"name\":\"" + name + "\"}]}";
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(j.c_str(), r));
  TEST_ASSERT_EQUAL(46, strlen(r.stops[0].name));
}

void test_overlongLineTokenDropped() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"lid":"x","lines":["SEV RB73","ABCDEFGHIJKLMNOP","81"]}]})", r));
  TEST_ASSERT_EQUAL_STRING("SEV RB73,81", r.stops[0].lines);
}

void test_provider_roundtrip() {
  Settings s{};
  strcpy(s.provider, "cvag-chemnitz");
  settingsToJson(s, buf, sizeof buf);
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(buf, r));
  TEST_ASSERT_EQUAL_STRING("cvag-chemnitz", r.provider);
}
void test_provider_missing() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[]})", r));
  TEST_ASSERT_EQUAL_STRING("kvg-kiel", r.provider);
}
void test_provider_unknown() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"provider":"xyz","stops":[]})", r));
  TEST_ASSERT_EQUAL_STRING("kvg-kiel", r.provider);
}

void test_hide() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"hide":["Bochum","","a,b","Chemnitz,"]})", r));
  TEST_ASSERT_EQUAL_STRING("Bochum", r.hide);
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"hide":["Bochum","Kiel"]})", r));
  TEST_ASSERT_EQUAL_STRING("Bochum,Kiel", r.hide);
  char buf[512];
  settingsToJson(r, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"hide\":[\"Bochum\",\"Kiel\"]"));
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[]})", r));  // old saved settings
  TEST_ASSERT_EQUAL_STRING("", r.hide);
}
void test_invert() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"invert":true})", r));
  TEST_ASSERT_TRUE(r.invert);
  char buf[512];
  settingsToJson(r, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"invert\":true"));
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[]})", r));  // old saved settings
  TEST_ASSERT_FALSE(r.invert);
}
void test_night() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[]})", r));  // old saved settings: off, 22:00-06:00
  TEST_ASSERT_FALSE(r.night);
  TEST_ASSERT_EQUAL(22 * 60, r.nightFrom);
  TEST_ASSERT_EQUAL(6 * 60, r.nightTo);
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"night":{"on":true,"from":"23:15","to":"6:30"}})", r));
  TEST_ASSERT_TRUE(r.night);
  TEST_ASSERT_EQUAL(23 * 60 + 15, r.nightFrom);
  TEST_ASSERT_EQUAL(6 * 60 + 30, r.nightTo);
  char buf[512];
  settingsToJson(r, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"night\":{\"on\":true,\"from\":\"23:15\",\"to\":\"06:30\"}"));
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"night":{"on":true,"from":"24:00","to":"7:60x"}})", r));
  TEST_ASSERT_EQUAL(22 * 60, r.nightFrom);  // invalid times fall back
  TEST_ASSERT_EQUAL(6 * 60, r.nightTo);
}
void test_inNight() {
  TEST_ASSERT_TRUE(inNight(22 * 60, 6 * 60, 23 * 60));  // across midnight
  TEST_ASSERT_TRUE(inNight(22 * 60, 6 * 60, 0));
  TEST_ASSERT_TRUE(inNight(22 * 60, 6 * 60, 22 * 60));
  TEST_ASSERT_FALSE(inNight(22 * 60, 6 * 60, 6 * 60));
  TEST_ASSERT_FALSE(inNight(22 * 60, 6 * 60, 12 * 60));
  TEST_ASSERT_TRUE(inNight(13 * 60, 15 * 60, 14 * 60));  // same day
  TEST_ASSERT_FALSE(inNight(13 * 60, 15 * 60, 15 * 60));
  TEST_ASSERT_FALSE(inNight(13 * 60, 15 * 60, 12 * 60));
  TEST_ASSERT_FALSE(inNight(8 * 60, 8 * 60, 8 * 60));  // empty window
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_provider_roundtrip);
  RUN_TEST(test_provider_missing);
  RUN_TEST(test_provider_unknown);
  RUN_TEST(test_overlongLineTokenDropped);
  RUN_TEST(test_roundtrip);
  RUN_TEST(test_emptyLines);
  RUN_TEST(test_maxStops);
  RUN_TEST(test_truncate);
  RUN_TEST(test_tooManyLines);
  RUN_TEST(test_fullSettingsFit);
  RUN_TEST(test_direction);
  RUN_TEST(test_walk);
  RUN_TEST(test_animate);
  RUN_TEST(test_brokenJson);
  RUN_TEST(test_missingLid);
  RUN_TEST(test_utf8Truncate);
  RUN_TEST(test_hide);
  RUN_TEST(test_invert);
  RUN_TEST(test_night);
  RUN_TEST(test_inNight);
  return UNITY_END();
}
