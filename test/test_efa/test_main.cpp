#include <unity.h>
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>
#include "efa.h"

static JsonDocument doc;

static void loadDeps(const char* json) {
  JsonDocument f;
  efaDepartureFilter(f);
  doc.clear();
  TEST_ASSERT_FALSE(deserializeJson(doc, json, DeserializationOption::Filter(f)));
}
static const char* readFile(const char* path) {
  static char buf[16384];
  FILE* f = fopen(path, "rb");
  TEST_ASSERT_NOT_NULL(f);
  size_t n = fread(buf, 1, sizeof buf - 1, f);
  buf[n] = 0;
  fclose(f);
  return buf;
}

void setUp() {}
void tearDown() {}

void test_iso() {
  TEST_ASSERT_EQUAL(localMinutes(2026, 12, 3, 14, 36), isoUtcMinutes("2026-12-03T14:36:00Z"));
  TEST_ASSERT_EQUAL(-1, isoUtcMinutes("kaputt"));
  TEST_ASSERT_EQUAL(-1, isoUtcMinutes(nullptr));
}
void test_fixture() {
  loadDeps(readFile("test/fixtures/efa_dm_chemnitz_zentralhaltestelle.json"));
  Departure out[40];
  int n = parseEfaDepartures(doc, "", 60, out, 40);
  TEST_ASSERT_TRUE(n > 0);
  bool found = false;
  for (int i = 0; i < n; i++)
    if (!strcmp(out[i].line, "31") && !strcmp(out[i].dest, "Chemnitz, Yorckgebiet")) {
      found = true;
      TEST_ASSERT_EQUAL(localMinutes(2026, 12, 3, 15, 36), out[i].planMin);
      TEST_ASSERT_EQUAL(localMinutes(2026, 12, 3, 15, 47), out[i].realMin);
      TEST_ASSERT_EQUAL(11, delayMin(out[i]));
      TEST_ASSERT_FALSE(out[i].cancelled);
    }
  TEST_ASSERT_TRUE(found);
}
void test_vrr_bochum() {
  loadDeps(readFile("test/fixtures/efa_dm_bochum_hiltroper_busch.json"));
  Departure out[10];
  int n = parseEfaDepartures(doc, "353", 60, out, 10);
  TEST_ASSERT_EQUAL(6, n);
  TEST_ASSERT_EQUAL_STRING("Bochum Kirchharpener Str.", out[5].dest);
  TEST_ASSERT_EQUAL(localMinutes(2026, 12, 4, 16, 5), out[5].planMin);
  TEST_ASSERT_EQUAL(7, delayMin(out[5]));
  TEST_ASSERT_EQUAL(1, parseEfaDepartures(doc, "NE2", 60, out, 10));
  TEST_ASSERT_EQUAL_STRING("Bochum Hbf über Hiltrop u. Harpen", out[0].dest);
}
void test_implausible_dropped() {
  loadDeps(readFile("test/fixtures/efa_dm_chemnitz_zentralhaltestelle.json"));
  Departure out[40];
  int n = parseEfaDepartures(doc, "", 60, out, 40);
  for (int i = 0; i < n; i++) TEST_ASSERT_FALSE(!strcmp(out[i].line, "5") && !strcmp(out[i].dest, "Chemnitz, Hutholz"));
}
void test_filter() {
  loadDeps(readFile("test/fixtures/efa_dm_chemnitz_zentralhaltestelle.json"));
  Departure out[40];
  int n = parseEfaDepartures(doc, "21", 60, out, 40);
  TEST_ASSERT_TRUE(n >= 2);
  for (int i = 0; i < n; i++) TEST_ASSERT_EQUAL_STRING("21", out[i].line);
}
void test_no_estimated() {
  loadDeps(R"({"stopEvents":[{"departureTimePlanned":"2026-12-03T14:00:00Z","transportation":{"number":"7","destination":{"name":"X"}}}]})");
  Departure out[2];
  TEST_ASSERT_EQUAL(1, parseEfaDepartures(doc, "", 60, out, 2));
  TEST_ASSERT_EQUAL(-1, out[0].realMin);
  TEST_ASSERT_EQUAL(localMinutes(2026, 12, 3, 15, 0), out[0].planMin);
}
void test_cancelled() {
  loadDeps(R"({"stopEvents":[
    {"departureTimePlanned":"2026-12-03T14:00:00Z","isCancelled":true,"transportation":{"number":"7","destination":{"name":"X"}}},
    {"departureTimePlanned":"2026-12-03T14:05:00Z","realtimeStatus":["MONITORED","TRIP_CANCELLED"],"transportation":{"number":"7","destination":{"name":"Y"}}},
    {"departureTimePlanned":"2026-12-03T14:10:00Z","realtimeStatus":["MONITORED"],"transportation":{"number":"7","destination":{"name":"Z"}}}]})");
  Departure out[3];
  TEST_ASSERT_EQUAL(3, parseEfaDepartures(doc, "", 60, out, 3));
  TEST_ASSERT_TRUE(out[0].cancelled);
  TEST_ASSERT_TRUE(out[1].cancelled);
  TEST_ASSERT_FALSE(out[2].cancelled);
}
void test_missing_number() {
  loadDeps(R"({"stopEvents":[{"departureTimePlanned":"2026-12-03T14:00:00Z","transportation":{"destination":{"name":"X"}}},
    {"departureTimePlanned":"kaputt","transportation":{"number":"7"}}]})");
  Departure out[2];
  TEST_ASSERT_EQUAL(0, parseEfaDepartures(doc, "", 60, out, 2));
}
void test_schwebebahn() {  // no "number" at all, neither in the departures nor in the line list
  loadDeps(R"({"stopEvents":[{"departureTimePlanned":"2026-12-03T14:00:00Z","transportation":
    {"id":"wsw:77060: :H:j26","name":"Schwebebahn 60","disassembledName":"60","destination":{"name":"Wuppertal Oberbarmen Bf"}}}]})");
  Departure out[2];
  TEST_ASSERT_EQUAL(1, parseEfaDepartures(doc, "60>H", 60, out, 2));
  TEST_ASSERT_EQUAL_STRING("60", out[0].line);
  JsonDocument f, d;
  efaLineFilter(f);
  TEST_ASSERT_FALSE(deserializeJson(d, R"({"lines":[{"id":"wsw:77060: :H:j26","name":"Schwebebahn 60","disassembledName":"60","destination":{"name":"Oberbarmen"}}]})",
                                    DeserializationOption::Filter(f)));
  LineInfo lines[2];
  TEST_ASSERT_EQUAL(1, parseEfaLines(d, lines, 0, 2));
  TEST_ASSERT_EQUAL_STRING("60", lines[0].name);
}
void test_empty() {
  Departure out[2];
  loadDeps(R"({"stopEvents":[]})");
  TEST_ASSERT_EQUAL(0, parseEfaDepartures(doc, "", 60, out, 2));
  loadDeps("{}");
  TEST_ASSERT_EQUAL(-1, parseEfaDepartures(doc, "", 60, out, 2));
}
void test_direction() {
  JsonDocument f, d;
  efaDepartureFilter(f);
  deserializeJson(d, R"({"stopEvents":[
    {"departureTimePlanned":"2026-12-17T11:00:00Z","transportation":{"id":"vrs:1: :H:696","number":"SB54","destination":{"name":"Overath"}}},
    {"departureTimePlanned":"2026-12-17T11:05:00Z","transportation":{"id":"vrs:1: :R:696","number":"SB54","destination":{"name":"Eitorf"}}}]})",
                  DeserializationOption::Filter(f));
  Departure out[2];
  TEST_ASSERT_EQUAL(2, parseEfaDepartures(d, "SB54", 60, out, 2));
  TEST_ASSERT_EQUAL(1, parseEfaDepartures(d, "SB54>R", 60, out, 2));
  TEST_ASSERT_EQUAL_STRING("Eitorf", out[0].dest);
}
void test_lines() {  // adds to the departures' lines; "S1" is the "S 1" already there
  JsonDocument d;
  deserializeJson(d, R"({"lines":[{"number":"N11"},{"number":"S1","id":"ddb:920S1:C:R:j26","destination":{"name":"Dortmund"}},{"number":"S1","id":"ddb:920S1: :H:j26","destination":{"name":"Solingen"}},{"number":"2"},{"number":"2"},{"number":""},{}]})");
  LineInfo out[4] = {{"C11", {}}, {"S 1", {"", "Essen"}}};
  TEST_ASSERT_EQUAL(4, parseEfaLines(d, out, 2, 4));
  TEST_ASSERT_EQUAL_STRING("2", out[3].name);
  for (const LineInfo& l : out)
    if (!strcmp(l.name, "S 1")) {
      TEST_ASSERT_EQUAL_STRING("Solingen", l.to[0]);
      TEST_ASSERT_EQUAL_STRING("Essen / Dortmund", l.to[1]);
    }
  TEST_ASSERT_EQUAL(4, parseEfaLines(d, out, 4, 4));
}
void test_stops() {
  JsonDocument f, d, res;
  efaStopFilter(f);
  TEST_ASSERT_FALSE(deserializeJson(d, readFile("test/fixtures/efa_stopfinder_chemnitz.json"), DeserializationOption::Filter(f)));
  JsonArray arr = res.to<JsonArray>();
  int n = parseEfaStops(d, arr, 10);
  TEST_ASSERT_TRUE(n >= 3);
  bool found = false;
  for (JsonObject o : arr)
    if (!strcmp(o["name"] | "", "Chemnitz, Hauptbahnhof")) found = !strcmp(o["lid"] | "", "de:14511:30062");
  TEST_ASSERT_TRUE(found);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_iso);
  RUN_TEST(test_fixture);
  RUN_TEST(test_vrr_bochum);
  RUN_TEST(test_implausible_dropped);
  RUN_TEST(test_filter);
  RUN_TEST(test_no_estimated);
  RUN_TEST(test_cancelled);
  RUN_TEST(test_missing_number);
  RUN_TEST(test_schwebebahn);
  RUN_TEST(test_empty);
  RUN_TEST(test_direction);
  RUN_TEST(test_lines);
  RUN_TEST(test_stops);
  return UNITY_END();
}
