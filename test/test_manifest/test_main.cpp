#include <unity.h>
#include <cstring>
#include "manifest.h"

void setUp() {}
void tearDown() {}

static const char* OK =
    R"({"version":"1.2.0","url":"https://github.com/FelixGaebler/busanzeige/releases/download/v1.2.0/firmware.bin","md5":"0123456789abcdef0123456789ABCDEF"})";

void test_ok() {
  Manifest m{};
  TEST_ASSERT_TRUE(parseManifest(OK, m));
  TEST_ASSERT_EQUAL_STRING("1.2.0", m.version);
  TEST_ASSERT_EQUAL_STRING("0123456789abcdef0123456789ABCDEF", m.md5);
  TEST_ASSERT_EQUAL(0, strncmp(m.url, "https://github.com/", 19));
}
void test_bad_md5() {
  Manifest m{};
  TEST_ASSERT_FALSE(parseManifest(R"({"version":"1.0.0","url":"https://x/f.bin","md5":"abc"})", m));
  TEST_ASSERT_FALSE(parseManifest(R"({"version":"1.0.0","url":"https://x/f.bin","md5":"zz23456789abcdef0123456789abcdef"})", m));
}
void test_http_url() {
  Manifest m{};
  TEST_ASSERT_FALSE(parseManifest(R"({"version":"1.0.0","url":"http://x/f.bin","md5":"0123456789abcdef0123456789abcdef"})", m));
}
void test_missing() {
  Manifest m{};
  TEST_ASSERT_FALSE(parseManifest(R"({"url":"https://x/f.bin","md5":"0123456789abcdef0123456789abcdef"})", m));
  TEST_ASSERT_FALSE(parseManifest("{kaputt", m));
  TEST_ASSERT_FALSE(parseManifest(nullptr, m));
}
void test_compare() {
  TEST_ASSERT_TRUE(compareVersions("1.10.0", "1.9.3") > 0);
  TEST_ASSERT_EQUAL(0, compareVersions("1.2.0", "1.2.0"));
  TEST_ASSERT_TRUE(compareVersions("0.0.0-dev", "0.0.1") < 0);
  TEST_ASSERT_TRUE(compareVersions("2.0", "1.9.9") > 0);
  TEST_ASSERT_TRUE(compareVersions("1.0.1", "1.0.2-crash") < 0);
  TEST_ASSERT_TRUE(compareVersions("1.11", "1.0.10") > 0);  // switch to two-part versions
  TEST_ASSERT_TRUE(compareVersions("1.12", "1.11") > 0);
  TEST_ASSERT_TRUE(compareVersions("0.0-dev", "1.11") < 0);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_ok);
  RUN_TEST(test_bad_md5);
  RUN_TEST(test_http_url);
  RUN_TEST(test_missing);
  RUN_TEST(test_compare);
  return UNITY_END();
}
