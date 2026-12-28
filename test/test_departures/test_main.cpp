#include <unity.h>
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include "departures.h"

static JsonDocument doc;

static void loadJson(const char* json) {
  JsonDocument filter;
  stationBoardFilter(filter);
  doc.clear();
  TEST_ASSERT_FALSE(deserializeJson(doc, json, DeserializationOption::Filter(filter)));
}

static void loadFixture(const char* path = "test/fixtures/stationboard_dreiecksplatz.json") {
  FILE* f = fopen(path, "rb");
  TEST_ASSERT_NOT_NULL(f);
  static char buf[32768];
  size_t n = fread(buf, 1, sizeof(buf) - 1, f);
  buf[n] = 0;
  fclose(f);
  loadJson(buf);
}

void setUp() {}
void tearDown() {}

void test_localMinutes_epoch() { TEST_ASSERT_EQUAL(0, localMinutes(1970, 1, 1, 0, 0)); }
void test_localMinutes_leap() {
  TEST_ASSERT_EQUAL(localMinutes(2024, 2, 28, 0, 0) + 2 * 1440, localMinutes(2024, 3, 1, 0, 0));
}
void test_hafas_plain() {
  TEST_ASSERT_EQUAL(localMinutes(2026, 11, 24, 19, 56), hafasMinutes("20261124", "195600"));
}
void test_hafas_dayPrefix() {
  TEST_ASSERT_EQUAL(localMinutes(2026, 11, 25, 0, 15), hafasMinutes("20261124", "01001500"));
}
void test_hafas_monthRollover() {
  TEST_ASSERT_EQUAL(localMinutes(2026, 12, 1, 0, 5), hafasMinutes("20261130", "01000500"));
}
void test_lineAllowed_empty() { TEST_ASSERT_TRUE(lineAllowed("81", 0, "")); }
void test_lineAllowed_exactToken() {
  TEST_ASSERT_FALSE(lineAllowed("1", 0, "11,51"));
  TEST_ASSERT_TRUE(lineAllowed("51", 0, "11,51"));
  TEST_ASSERT_TRUE(lineAllowed("11", 0, "11,51"));
  TEST_ASSERT_TRUE(lineAllowed("S 1", 0, "U11,S1"));
  TEST_ASSERT_TRUE(lineAllowed("S1", 0, "S 1,U11"));
  TEST_ASSERT_FALSE(lineAllowed("S 1", 0, "S 11"));
  TEST_ASSERT_FALSE(lineAllowed("S 11", 0, "S1"));
}

void test_lineAllowed_direction() {
  TEST_ASSERT_TRUE(lineAllowed("SB54", 'H', "81,SB54>H"));
  TEST_ASSERT_FALSE(lineAllowed("SB54", 'R', "SB54>H,81"));
  TEST_ASSERT_TRUE(lineAllowed("SB54", 'R', "SB54"));
  TEST_ASSERT_TRUE(lineAllowed("SB54", 0, "SB54>H"));
  TEST_ASSERT_FALSE(lineAllowed("SB5", 'H', "SB54>H"));
}
void test_parse_direction() {
  Departure out[2];
  loadJson(R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[{"name":"Bus 11"}]},"jnyL":[
    {"prodX":0,"dirFlg":"1","dirTxt":"A","date":"20261124","stbStop":{"dTimeS":"120000"}},
    {"prodX":0,"dirFlg":"2","dirTxt":"B","date":"20261124","stbStop":{"dTimeS":"121000"}}]}}]})");
  TEST_ASSERT_EQUAL(1, parseStationBoard(doc, "11>R", out, 2));
  TEST_ASSERT_EQUAL_STRING("B", out[0].dest);
}

void test_parse_fixture_all() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "", out, 20);
  TEST_ASSERT_TRUE(n >= 8);
  TEST_ASSERT_EQUAL_STRING("81", out[0].line);
  TEST_ASSERT_EQUAL_STRING("Suchsdorf", out[0].dest);
  TEST_ASSERT_EQUAL(hafasMinutes("20261124", "195600"), out[0].planMin);
  TEST_ASSERT_EQUAL(hafasMinutes("20261124", "200200"), out[0].realMin);
  TEST_ASSERT_EQUAL(6, delayMin(out[0]));
  TEST_ASSERT_FALSE(out[0].cancelled);
}
void test_parse_lineStrip() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "", out, 20);
  for (int i = 0; i < n; i++) TEST_ASSERT_NOT_EQUAL(0, strncmp(out[i].line, "Bus", 3));
}
void test_parse_noRealtime() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "", out, 20);
  bool found = false;
  for (int i = 0; i < n; i++)
    if (!strcmp(out[i].line, "51") && !strcmp(out[i].dest, "Reventloubrücke")) {
      found = true;
      TEST_ASSERT_EQUAL(-1, out[i].realMin);
      TEST_ASSERT_EQUAL(0, delayMin(out[i]));
    }
  TEST_ASSERT_TRUE(found);
}
void test_parse_filter() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "12,62", out, 20);
  TEST_ASSERT_TRUE(n >= 3);
  for (int i = 0; i < n; i++)
    TEST_ASSERT_TRUE(!strcmp(out[i].line, "12") || !strcmp(out[i].line, "62"));
}
void test_parse_cancelled() {
  Departure out[4];
  loadJson(R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[{"name":"Bus 5"}]},"jnyL":[
    {"prodX":0,"dirTxt":"A","date":"20261124","stbStop":{"dTimeS":"120000","dCncl":true}},
    {"prodX":0,"dirTxt":"B","date":"20261124","isCncl":true,"stbStop":{"dTimeS":"121000"}},
    {"prodX":0,"dirTxt":"C","date":"20261124","stbStop":{"dTimeS":"122000"}}]}}]})");
  TEST_ASSERT_EQUAL(3, parseStationBoard(doc, "", out, 4));
  TEST_ASSERT_TRUE(out[0].cancelled);
  TEST_ASSERT_TRUE(out[1].cancelled);
  TEST_ASSERT_FALSE(out[2].cancelled);
  TEST_ASSERT_EQUAL_STRING("5", out[0].line);
}
void test_parse_error() {
  Departure out[4];
  loadJson(R"({"svcResL":[{"err":"PARSE"}]})");
  TEST_ASSERT_EQUAL(-1, parseStationBoard(doc, "", out, 4));
}
void test_parse_emptyList() {
  Departure out[4];
  loadJson(R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[]},"jnyL":[]}}]})");
  TEST_ASSERT_EQUAL(0, parseStationBoard(doc, "", out, 4));
}
void test_parse_maxRespected() {
  loadFixture();
  Departure out[3];
  TEST_ASSERT_EQUAL(3, parseStationBoard(doc, "", out, 3));
}
void test_delay_early() {
  Departure d{};
  d.planMin = 100;
  d.realMin = 98;
  TEST_ASSERT_EQUAL(0, delayMin(d));
}
void test_leave() {  // five minutes on foot: gone five minutes before it is
  Departure d{};
  d.planMin = 100, d.realMin = 103, d.walk = 5;
  TEST_ASSERT_EQUAL(98, leaveMin(d));
  d.walk = 0;
  TEST_ASSERT_EQUAL(103, leaveMin(d));
}
static Departure trip(const char* line, long plan, long real = -1, int walk = 0) {
  Departure d{};
  strcpy(d.line, line), strcpy(d.dest, "Hbf");
  d.planMin = plan, d.realMin = real, d.walk = walk;
  return d;
}
void test_leavingRow() {
  Departure shown[3] = {trip("1", 100), trip("2", 102, 104), trip("3", 110, -1, 5)}, all[3] = {shown[0], shown[1], shown[2]};
  TEST_ASSERT_EQUAL(-1, leavingRow(shown, 3, all, 3, 100));  // "jetzt" stays for its minute
  TEST_ASSERT_EQUAL(0, leavingRow(shown, 3, all, 3, 101));
  TEST_ASSERT_EQUAL(-1, leavingRow(shown + 1, 2, all, 3, 104));
  TEST_ASSERT_EQUAL(0, leavingRow(shown + 1, 2, all, 3, 105));
  TEST_ASSERT_EQUAL(0, leavingRow(shown + 2, 1, all, 3, 106));  // out of reach on foot
  all[0].realMin = 107;  // late: only further down
  TEST_ASSERT_EQUAL(-1, leavingRow(shown, 3, all, 3, 101));
  TEST_ASSERT_EQUAL(0, leavingRow(shown, 3, all + 1, 2, 100));   // no longer listed, and it was due
  TEST_ASSERT_EQUAL(-1, leavingRow(shown, 3, all + 1, 2, 95));   // no longer listed, but it was not
  shown[0].cancelled = true;
  TEST_ASSERT_EQUAL(-1, leavingRow(shown, 3, all + 1, 2, 101));  // nothing comes
}
void test_parse_vehicle() {  // both feeds say what comes, and whose it is
  Departure out[2];
  loadJson(R"({"svcResL":[{"err":"OK","res":{"common":{"opL":[{"name":"VHH"},{"name":"Hamburger Hochbahn AG"}],"prodL":[
    {"name":"U3","oprX":1,"prodCtx":{"catOutL":"U"}},{"name":"Bus 5"}]},"jnyL":[
    {"prodX":0,"dirTxt":"A","date":"20261124","stbStop":{"dTimeS":"120000"}},
    {"prodX":1,"dirTxt":"B","date":"20261124","stbStop":{"dTimeS":"121000"}}]}}]})");
  TEST_ASSERT_EQUAL(2, parseStationBoard(doc, "", out, 2));
  TEST_ASSERT_TRUE(Kind::METRO == out[0].kind);
  TEST_ASSERT_EQUAL(operatorOf("Hamburger Hochbahn AG"), out[0].op);
  TEST_ASSERT_TRUE(Kind::OTHER == out[1].kind);
  TEST_ASSERT_EQUAL(0, out[1].op);
}
void test_sort() {
  Departure d[3]{};
  d[0].planMin = 10; d[0].realMin = -1;
  d[1].planMin = 5;  d[1].realMin = 12;
  d[2].planMin = 8;  d[2].realMin = 8;
  sortDepartures(d, 3);
  TEST_ASSERT_EQUAL(8, effectiveMin(d[0]));
  TEST_ASSERT_EQUAL(10, effectiveMin(d[1]));
  TEST_ASSERT_EQUAL(12, effectiveMin(d[2]));
}
void test_uniqueLines() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "", out, 20);
  LineInfo lines[20];
  int u = uniqueLines(out, n, lines, 20);
  TEST_ASSERT_TRUE(u >= 6);
  std::set<std::string> seen;
  int i11 = -1, i62 = -1;
  for (int i = 0; i < u; i++) {
    TEST_ASSERT_TRUE(seen.insert(lines[i].name).second);
    if (!strcmp(lines[i].name, "11")) i11 = i;
    if (!strcmp(lines[i].name, "62")) i62 = i;
  }
  TEST_ASSERT_TRUE(i11 >= 0 && i62 > i11);
}

void test_parse_longLineName() {
  Departure out[2];
  loadJson(R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[{"name":"SEV RB73"},{"name":"SEVRE70X"}]},"jnyL":[
    {"prodX":0,"dirTxt":"A","date":"20261124","stbStop":{"dTimeS":"120000"}},
    {"prodX":1,"dirTxt":"B","date":"20261124","stbStop":{"dTimeS":"121000"}}]}}]})");
  TEST_ASSERT_EQUAL(2, parseStationBoard(doc, "", out, 2));
  TEST_ASSERT_EQUAL_STRING("SEV RB73", out[0].line);
  TEST_ASSERT_EQUAL_STRING("SEVRE70X", out[1].line);
  TEST_ASSERT_EQUAL(1, parseStationBoard(doc, "SEV RB73", out, 2));
}
void test_merge_keepsPerStop() {
  Departure a[2]{}, b[1]{};
  a[0].planMin = 10; a[0].realMin = -1;
  a[1].planMin = 30; a[1].realMin = -1;
  b[0].planMin = 20; b[0].realMin = 25;
  const Departure* lists[2] = {a, b};
  int counts[2] = {2, 1};
  Departure out[3];
  TEST_ASSERT_EQUAL(3, mergeDepartures(lists, counts, 2, out, 3));
  TEST_ASSERT_EQUAL(10, effectiveMin(out[0]));
  TEST_ASSERT_EQUAL(25, effectiveMin(out[1]));
  TEST_ASSERT_EQUAL(30, effectiveMin(out[2]));
  TEST_ASSERT_EQUAL(2, mergeDepartures(lists, counts, 2, out, 2));
}

void test_parse_vbb() {  // BVG lines via VBB HAFAS: names without "Bus " prefix
  loadFixture("test/fixtures/stationboard_vbb_alexanderplatz.json");
  Departure out[10];
  TEST_ASSERT_EQUAL(8, parseStationBoard(doc, "", out, 10));
  TEST_ASSERT_EQUAL(2, parseStationBoard(doc, "M4", out, 10));
  TEST_ASSERT_EQUAL_STRING("Falkenberg", out[1].dest);
  TEST_ASSERT_EQUAL(-1, out[1].realMin);  // no realtime
  TEST_ASSERT_EQUAL(1, parseStationBoard(doc, "300", out, 10));
  TEST_ASSERT_EQUAL(1, parseStationBoard(doc, "S5", out, 10));
  TEST_ASSERT_EQUAL(1, delayMin(out[0]));
}
static void checkHide(const char* in, const char* csv, const char* want) {
  char s[40];
  strcpy(s, in);
  hideWords(s, csv);
  TEST_ASSERT_EQUAL_STRING(want, s);
}
void test_hideWords() {
  checkHide("Bochum Blankensteiner Str.", "Bochum", "Blankensteiner Str.");
  checkHide("Chemnitz, Yorckgebiet", "chemnitz", "Yorckgebiet");
  checkHide("Castrop-Rauxel Münsterplatz", " Castrop-Rauxel ", "Münsterplatz");
  checkHide("Bochum Hbf über Hiltrop", "Kiel, Bochum", "Hbf über Hiltrop");
  checkHide("Bochumer Str.", "Bochum", "Bochumer Str.");  // only whole words
  checkHide("Bochum", "Bochum", "Bochum");                // never empty
  checkHide("Kiel Hbf", "", "Kiel Hbf");
  checkHide("Hbf Kiel", "Kiel", "Hbf");
  checkHide("Schenefeld(b Hamburg) Aneken", "Hamburg", "Schenefeld Aneken");  // whole bracket goes
  checkHide("Wedel(Holstein)", "Hamburg", "Wedel(Holstein)");
  checkHide("Hamburg Airport (Flughafen)", "Hamburg", "Airport (Flughafen)");
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parse_longLineName);
  RUN_TEST(test_merge_keepsPerStop);
  RUN_TEST(test_localMinutes_epoch);
  RUN_TEST(test_localMinutes_leap);
  RUN_TEST(test_hafas_plain);
  RUN_TEST(test_hafas_dayPrefix);
  RUN_TEST(test_hafas_monthRollover);
  RUN_TEST(test_lineAllowed_empty);
  RUN_TEST(test_lineAllowed_exactToken);
  RUN_TEST(test_lineAllowed_direction);
  RUN_TEST(test_parse_direction);
  RUN_TEST(test_parse_fixture_all);
  RUN_TEST(test_parse_lineStrip);
  RUN_TEST(test_parse_noRealtime);
  RUN_TEST(test_parse_filter);
  RUN_TEST(test_parse_cancelled);
  RUN_TEST(test_parse_error);
  RUN_TEST(test_parse_emptyList);
  RUN_TEST(test_parse_maxRespected);
  RUN_TEST(test_delay_early);
  RUN_TEST(test_leave);
  RUN_TEST(test_leavingRow);
  RUN_TEST(test_parse_vehicle);
  RUN_TEST(test_sort);
  RUN_TEST(test_uniqueLines);
  RUN_TEST(test_hideWords);
  RUN_TEST(test_parse_vbb);
  return UNITY_END();
}
