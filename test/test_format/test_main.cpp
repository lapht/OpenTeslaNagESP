#include <unity.h>
#include <string.h>

#include "net/ApCredentialsFormat.h"

void setUp() {}
void tearDown() {}

void test_ssid_has_mac_suffix() {
  const uint8_t mac[6] = {0xDE, 0xAD, 0xBE, 0xEF, 0x3F, 0xA2};
  char buf[48];
  otn::formatSsid("OpenTeslaNag", mac, buf, sizeof(buf));
  TEST_ASSERT_EQUAL_STRING("OpenTeslaNag-3FA2", buf);
}

void test_ssid_zero_padded() {
  const uint8_t mac[6] = {0, 0, 0, 0, 0x01, 0x0B};
  char buf[48];
  otn::formatSsid("OpenTeslaNag", mac, buf, sizeof(buf));
  TEST_ASSERT_EQUAL_STRING("OpenTeslaNag-010B", buf);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_ssid_has_mac_suffix);
  RUN_TEST(test_ssid_zero_padded);
  return UNITY_END();
}
