#include <unity.h>
#include <cstring>
#include <initializer_list>
#include "providers.h"
#include "vehicles.h"

void setUp() {}
void tearDown() {}

static CarImage img, open;

static const char* carOf(const char* provider, const char* line, Kind kind, const char* op = "") {
  return carAt(carFor(provider, line, kind, operatorOf(op))).id;
}

void test_catalogue() {  // every vehicle fits its picture and has a door for the passenger
  for (int i = 0; i < carCount(); i++) {
    const Car& c = carAt(i);
    for (int k = 0; k < i; k++) TEST_ASSERT_TRUE_MESSAGE(strcmp(c.id, carAt(k).id), c.id);
    drawCar(c, "88888888888", 0, false, 1, img);  // the widest line number
    TEST_ASSERT_TRUE_MESSAGE(img.w > 20 && img.w < CAR_W, c.id);
    drawCar(c, "S2", 0, false, 1, img);
    drawCar(c, "S2", DOOR_STEPS, false, 1, open);
    int inside = 0;
    for (int r = 0; r < CAR_H; r++) {
      for (int x = 0; x < CAR_W; x++) {
        TEST_ASSERT_TRUE(img.px[r][x] < INKS && open.px[r][x] < INKS);
        TEST_ASSERT_TRUE_MESSAGE(x < img.w || img.px[r][x] == CLEAR, c.id);
        TEST_ASSERT_TRUE_MESSAGE(img.px[r][x] != INSIDE, c.id);
        inside += open.px[r][x] == INSIDE && x >= open.door && x < open.door + 6;
      }
    }
    TEST_ASSERT_TRUE_MESSAGE(inside >= 20, c.id);
    int special[INKS] = {};  // whatever is drawn has a colour, whatever has a colour is drawn
    for (int r = 0; r < CAR_H; r++)
      for (int x = 0; x < CAR_W; x++) special[img.px[r][x]]++;
    TEST_ASSERT_TRUE_MESSAGE(!special[RIM] == !c.more.rim, c.id);
    TEST_ASSERT_TRUE_MESSAGE(!special[PANEL] == !c.more.panel, c.id);
    if (strchr("YV", *c.plan)) continue;
    TEST_ASSERT_TRUE_MESSAGE(special[TRIM] && special[BELT] && special[SILL], c.id);
    TEST_ASSERT_EQUAL_HEX32_MESSAGE(c.more.trim ? c.more.trim : c.body, inkColor(c, TRIM, 1, false), c.id);
    TEST_ASSERT_EQUAL_HEX32_MESSAGE(c.more.chin ? c.more.chin : c.body, inkColor(c, CHIN, 1, false), c.id);
    TEST_ASSERT_EQUAL_HEX32_MESSAGE(c.more.mark ? c.more.mark : c.door, inkColor(c, MARK, 1, false), c.id);
  }
}
void test_passenger() {
  drawCar(carAt(0), "1", DOOR_STEPS, false, 1, img);
  drawCar(carAt(0), "1", DOOR_STEPS, true, 1, open);
  int shirt = 0;
  for (int r = 0; r < CAR_H; r++)
    for (int x = img.door; x < img.door + 6; x++) shirt += (open.px[r][x] == SHIRT) - (img.px[r][x] == SHIRT);
  TEST_ASSERT_TRUE(shirt > 5);
}
void test_kind() {
  TEST_ASSERT_TRUE(Kind::METRO == hafasKind("U       "));  // Berlin fills up with spaces
  TEST_ASSERT_TRUE(Kind::SBAHN == hafasKind("S"));
  TEST_ASSERT_TRUE(Kind::BUS == hafasKind("Bus"));
  TEST_ASSERT_TRUE(Kind::TRAM == hafasKind("Tram"));
  TEST_ASSERT_TRUE(Kind::FERRY == hafasKind("F"));
  TEST_ASSERT_TRUE(Kind::FAST == hafasKind("ICE"));
  TEST_ASSERT_TRUE(Kind::BUS == hafasKind("Niederflur"));  // Hamburg
  TEST_ASSERT_TRUE(Kind::FERRY == hafasKind("Katamaran"));
  TEST_ASSERT_TRUE(Kind::OTHER == hafasKind(""));
  TEST_ASSERT_TRUE(Kind::OTHER == hafasKind(nullptr));
  TEST_ASSERT_TRUE(Kind::TRAIN == efaKind(0));
  TEST_ASSERT_TRUE(Kind::TRAM == efaKind(4));
  TEST_ASSERT_TRUE(Kind::BUS == efaKind(17));  // rail replacement
  TEST_ASSERT_TRUE(Kind::HANGING == efaKind(11));
  TEST_ASSERT_TRUE(Kind::OTHER == efaKind(-1));
}
void test_karlsruhe() {
  TEST_ASSERT_EQUAL_STRING("net2012", carOf("kvv", "S2", Kind::TRAM, "VBK"));
  TEST_ASSERT_EQUAL_STRING("net2012", carOf("kvv", "3", Kind::TRAM, "VBK"));
  TEST_ASSERT_EQUAL_STRING("gt8c", carOf("kvv", "17", Kind::TRAM, "VBK"));
  TEST_ASSERT_EQUAL_STRING("gt6n", carOf("kvv", "5", Kind::TRAM));
  TEST_ASSERT_EQUAL_STRING("et2010", carOf("kvv", "S 4", Kind::TRAM, "AVG"));
  TEST_ASSERT_EQUAL_STRING("vbk-bus", carOf("kvv", "S2", Kind::BUS, "VBK"));  // rail replacement
  TEST_ASSERT_EQUAL_STRING("et2010", carOf("kvv", "S7", Kind::TRAM, "AVG"));  // since December 2026 also to Baden-Baden, formerly S71
  TEST_ASSERT_EQUAL_STRING("gt8m", carOf("kvv", "S8", Kind::TRAM, "AVG"));
  TEST_ASSERT_EQUAL_STRING("bwegt", carOf("kvv", "RE73", Kind::TRAIN));
  TEST_ASSERT_EQUAL_STRING("ice", carOf("kvv", "72", Kind::FAST, "DBFV"));
}
void test_rhine_ruhr() {
  TEST_ASSERT_EQUAL_STRING("tango", carOf("vrr", "U35", Kind::METRO, "BGSU"));
  TEST_ASSERT_EQUAL_STRING("variobahn", carOf("vrr", "302", Kind::TRAM, "BGST"));
  TEST_ASSERT_EQUAL_STRING("b-wagen", carOf("vrr", "U47", Kind::METRO, "DSW"));
  TEST_ASSERT_EQUAL_STRING("ngt8", carOf("vrr", "U43", Kind::METRO, "DSW"));
  TEST_ASSERT_EQUAL_STRING("bogestra-bus", carOf("vrr", "U43", Kind::BUS, "DSW"));  // rail replacement
  TEST_ASSERT_EQUAL_STRING("hf6", carOf("vrr", "U79", Kind::METRO, "RBG"));
  TEST_ASSERT_EQUAL_STRING("nf8", carOf("vrr", "U71", Kind::METRO, "RBG"));
  TEST_ASSERT_EQUAL_STRING("nf8", carOf("vrr", "706", Kind::TRAM, "RBG"));
  TEST_ASSERT_EQUAL_STRING("rheinbahn-bus", carOf("vrr", "835", Kind::BUS, "RBG"));
  TEST_ASSERT_EQUAL_STRING("b-wagen", carOf("vrr", "U79", Kind::METRO, "DVG"));
  TEST_ASSERT_EQUAL_STRING("dvg", carOf("vrr", "901", Kind::TRAM, "DVG"));
  TEST_ASSERT_EQUAL_STRING("essen-u", carOf("ruhrbahn", "U11", Kind::METRO));
  TEST_ASSERT_EQUAL_STRING("nf2", carOf("vrr", "107", Kind::TRAM, "EV-T"));
  TEST_ASSERT_EQUAL_STRING("s-rhein-ruhr", carOf("vrr", "S1", Kind::SBAHN, "DBNW"));
  TEST_ASSERT_EQUAL_STRING("db", carOf("rsvg", "S12", Kind::SBAHN, "DB"));  // Cologne's are red
  TEST_ASSERT_EQUAL_STRING("bonn", carOf("rsvg", "66", Kind::TRAM));
  TEST_ASSERT_EQUAL_STRING("rrx", carOf("vrr", "RE1", Kind::TRAIN, "NX"));
}
void test_other_networks() {
  TEST_ASSERT_EQUAL_STRING("schwebebahn", carOf("vrr", "60", Kind::HANGING, "WSW"));
  TEST_ASSERT_EQUAL_STRING("bvg-u", carOf("bvg", "U2", Kind::METRO, "Berliner Verkehrsbetriebe"));
  TEST_ASSERT_EQUAL_STRING("s-berlin", carOf("bvg", "S7", Kind::SBAHN, "S-Bahn Berlin GmbH"));
  TEST_ASSERT_EQUAL_STRING("bvg-bus", carOf("bvg", "200", Kind::BUS));
  TEST_ASSERT_EQUAL_STRING("dvb-tram", carOf("dvb-dresden", "3", Kind::TRAM));
  TEST_ASSERT_EQUAL_STRING("ferry", carOf("kvg-kiel", "F1", Kind::FERRY));
  TEST_ASSERT_EQUAL_STRING("svg-bus", carOf("svg-sylt", "1", Kind::BUS));
  TEST_ASSERT_EQUAL_STRING("db", carOf("svg-sylt", "RE6", Kind::TRAIN, "DB Regio AG"));
  TEST_ASSERT_EQUAL_STRING("ice", carOf("vrr", "1124", Kind::FAST, "DB Fernverkehr AG"));
  TEST_ASSERT_EQUAL_STRING("hha-u", carOf("hvv", "U3", Kind::METRO, "Hamburger Hochbahn AG"));
  TEST_ASSERT_EQUAL_STRING("hha-bus", carOf("hvv", "5", Kind::BUS, "Hamburger Hochbahn AG"));
  TEST_ASSERT_EQUAL_STRING("vhh-bus", carOf("hvv", "1", Kind::BUS, "Verkehrsbetriebe Hamburg-Holstein GmbH"));
  TEST_ASSERT_EQUAL_STRING("s-hamburg", carOf("hvv", "S1", Kind::SBAHN, "S-Bahn Hamburg"));
  TEST_ASSERT_EQUAL_STRING("ferry", carOf("hvv", "62", Kind::FERRY, "HADAG Seetouristik und Fährdienst AG"));
  TEST_ASSERT_EQUAL_STRING("db", carOf("hvv", "RE7", Kind::TRAIN, "DB Regio AG Nord"));
  for (int i = 0; i < providerCount(); i++)  // always something, whatever the feed says
    for (int k = 0; k <= int(Kind::HANGING); k++) TEST_ASSERT_TRUE(*carOf(providerAt(i).id, "1", Kind(k)));
}
void test_front() {  // what the vehicle has touched, from its roof to the wheels
  uint8_t front[CAR_H];
  for (int i = 0; i < carCount(); i++) {
    drawCar(carAt(i), "2", 0, false, 1, img);
    carFront(img, front);
    int widest = 0;
    for (int r = 0; r < CAR_H; r++) {
      TEST_ASSERT_TRUE(front[r] > 0 && front[r] <= img.w);
      for (int x = front[r]; x < img.w; x++) TEST_ASSERT_EQUAL(CLEAR, img.px[r][x]);
      if (front[r] > widest) widest = front[r];
    }
    TEST_ASSERT_INT_WITHIN(3, img.w, widest);
  }
}
void test_scene() {  // comes from the left, stands with open doors, leaves to the right
  drawCar(carAt(0), "2", 0, false, 1, img);
  const int stop = carStop(img.w, 52, 267), w = img.w * CAR_SCALE;
  TEST_ASSERT_TRUE(stop >= 0 && stop + w <= 320);
  TEST_ASSERT_EQUAL(-w, sceneAt(0, stop, img).x);
  int before = -w;
  for (uint32_t t = 0; t <= SCENE_MS; t += 20) {
    const Scene s = sceneAt(t, stop, img);
    TEST_ASSERT_TRUE(s.x >= before);
    TEST_ASSERT_TRUE(!s.open || s.x == stop);  // never moves with open doors
    before = s.x;
  }
  TEST_ASSERT_EQUAL(DOOR_STEPS, sceneAt(3000, stop, img).open);
  TEST_ASSERT_TRUE(sceneAt(3000, stop, img).boarded);
  TEST_ASSERT_TRUE(before >= 320);
  TEST_ASSERT_TRUE(sceneAt(SCENE_MS, stop, img).over);
}

static tm day(int y, int mo, int d) {
  tm t{};
  t.tm_year = y - 1900, t.tm_mon = mo - 1, t.tm_mday = d, t.tm_hour = 12;
  return t;
}
static void count(const tm& t, int out[GUESTS]) {
  memset(out, 0, GUESTS * sizeof *out);
  for (uint32_t i = 0; i < 12000; i++) out[guestFor(i * 2654435761u, t)]++;
}
void test_guests() {
  int n[GUESTS];
  count(day(2026, 7, 14), n);
  TEST_ASSERT_INT_WITHIN(250, 11000, n[PERSON]);  // about one in twelve is somebody else
  for (int g : {CAT, DUCK, PENGUIN, ALIEN}) TEST_ASSERT_INT_WITHIN(80, 250, n[g]);
  TEST_ASSERT_EQUAL(0, n[GHOST] + n[BUNNY] + n[SANTA]);
  const struct { tm t; Guest who; } DAYS[] = {{day(2026, 10, 31), GHOST}, {day(2026, 4, 5), BUNNY}, {day(2026, 4, 6), BUNNY}, {day(2026, 12, 24), SANTA}, {day(2026, 12, 26), SANTA}};
  for (const auto& d : DAYS) {
    count(d.t, n);
    TEST_ASSERT_INT_WITHIN(300, 6000, n[d.who]);
    TEST_ASSERT_EQUAL(12000, n[d.who] + n[PERSON]);
  }
}
void test_guest_pictures() {
  for (int g = 0; g < GUESTS; g++) {
    for (int f = 0; f < 3; f++) {
      int dots = 0;
      for (int r = 0; r < MAN_H; r++) {
        const char* row = manRow(f, r, Guest(g));
        TEST_ASSERT_EQUAL(MAN_W, strlen(row));
        TEST_ASSERT_EQUAL(MAN_W, strspn(row, " hscp"));
        for (int c = 0; c < MAN_W; c++) dots += row[c] != ' ';
      }
      TEST_ASSERT_TRUE(dots >= 10);
    }
    drawCar(carAt(0), "2", DOOR_STEPS, true, 1, img, Guest(g));  // stands in the open door
    int seen = 0;
    for (int r = 0; r < CAR_H; r++)
      for (int x = 0; x < CAR_W; x++) {
        TEST_ASSERT_TRUE(img.px[r][x] < INKS);
        const bool guest = g ? img.px[r][x] >= GUEST_SKIN : img.px[r][x] >= SKIN && img.px[r][x] <= TROUSERS;
        if (g && guest) TEST_ASSERT_TRUE(x >= img.door && x < img.door + 6);  // the others on board stay who they are
        seen += guest;
      }
    TEST_ASSERT_TRUE(seen >= 9);
  }
  TEST_ASSERT_NOT_EQUAL(inkColor(carAt(0), HAIR, 1, false), inkColor(carAt(0), GUEST_HAIR, 1, false, CAT));
  TEST_ASSERT_EQUAL(inkColor(carAt(0), HAIR, 1, false), inkColor(carAt(0), HAIR, 1, false, CAT));
  TEST_ASSERT_EQUAL(inkColor(carAt(0), BODY, 1, false), inkColor(carAt(0), BODY, 1, false, CAT));  // the vehicle stays as it is
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_catalogue);
  RUN_TEST(test_passenger);
  RUN_TEST(test_kind);
  RUN_TEST(test_karlsruhe);
  RUN_TEST(test_rhine_ruhr);
  RUN_TEST(test_other_networks);
  RUN_TEST(test_front);
  RUN_TEST(test_scene);
  RUN_TEST(test_guests);
  RUN_TEST(test_guest_pictures);
  return UNITY_END();
}
