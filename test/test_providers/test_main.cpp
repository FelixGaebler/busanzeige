#include <unity.h>
#include <cstring>
#include "providers.h"

void setUp() {}
void tearDown() {}

void test_default_is_kvg() {
  TEST_ASSERT_EQUAL_STRING("kvg-kiel", providerById("").id);
  TEST_ASSERT_EQUAL_STRING("kvg-kiel", providerById(nullptr).id);
  TEST_ASSERT_EQUAL_STRING("kvg-kiel", providerById("gibtsnicht").id);
  TEST_ASSERT_EQUAL_STRING("kvg-kiel", providerAt(0).id);
}
void test_cvag() {
  const Provider& p = providerById("cvag-chemnitz");
  TEST_ASSERT_EQUAL_STRING("cvag-chemnitz", p.id);
  TEST_ASSERT_TRUE(p.protocol == Protocol::EFA);
  TEST_ASSERT_EQUAL_STRING("https://efa.vvo-online.de/VMSSL3/", p.endpoint);
  TEST_ASSERT_EQUAL_STRING("CVAG Chemnitz", p.name);
}
void test_vrr() {
  const Provider& p = providerById("vrr");
  TEST_ASSERT_EQUAL_STRING("vrr", p.id);
  TEST_ASSERT_TRUE(p.protocol == Protocol::EFA);
  TEST_ASSERT_EQUAL_STRING("https://efa.vrr.de/vrr/", p.endpoint);
}
void test_ids_unique() {
  TEST_ASSERT_TRUE(providerCount() >= 2);
  for (int i = 0; i < providerCount(); i++)
    for (int k = i + 1; k < providerCount(); k++) TEST_ASSERT_NOT_EQUAL(0, strcmp(providerAt(i).id, providerAt(k).id));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_default_is_kvg);
  RUN_TEST(test_cvag);
  RUN_TEST(test_vrr);
  RUN_TEST(test_ids_unique);
  return UNITY_END();
}
