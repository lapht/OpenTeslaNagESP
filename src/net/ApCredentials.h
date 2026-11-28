#pragma once
#include <Arduino.h>

// SoftAP name and password.
//
// SSID: OTN_AP_SSID if set at build time, otherwise "OpenTeslaNag-XXXX" (last
// two bytes of the SoftAP MAC).
// Password: OTN_AP_PASSWORD (default "teslanag", override at build time).
// Fixed on purpose: the user must be able to join from a phone without a PC.
struct ApCredentials {
  String ssid;
  String password;
  bool customPassword = false;  // true if OTN_AP_PASSWORD differs from the default
};

ApCredentials loadApCredentials();
