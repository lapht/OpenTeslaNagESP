#include "WebUi.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <AsyncTCP.h>
#include <DNSServer.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WiFi.h>

#include "../config.h"
#include "../net/ApCredentials.h"

static AsyncWebServer server(80);
static DNSServer dns;  // async (AsyncUDP) in Arduino-ESP32 3.x, no loop() call needed
static WebUi::Snapshot snapshotFn;
static WebUi::TogglePause toggleFn;

static void ageOrNull(JsonObject o, const char* key, uint32_t count, uint32_t ageMs) {
  if (count > 0) o[key] = ageMs; else o[key] = nullptr;
}

#if OTN_CAPTIVE_PORTAL
static bool isOwnHost(AsyncWebServerRequest* req) {
  String host = req->host();
  int colon = host.indexOf(':');
  if (colon >= 0) host = host.substring(0, colon);
  host.toLowerCase();
  if (host.isEmpty()) return true;
  if (host == OTN_DNS_NAME) return true;
  if (host == String(OTN_MDNS_NAME) + ".local") return true;
  return host == WiFi.softAPIP().toString();
}
#endif

static void startNameServices(const IPAddress& ip) {
#if OTN_CAPTIVE_PORTAL
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  bool ok = dns.start(53, "*", ip);
#else
  dns.setErrorReplyCode(DNSReplyCode::NonExistentDomain);
  bool ok = dns.start(53, OTN_DNS_NAME, ip);
#endif
  if (!ok) Serial.println("[web] DNS server failed to start");
  if (MDNS.begin(OTN_MDNS_NAME)) {
    MDNS.addService("http", "tcp", 80);
  } else {
    Serial.println("[web] mDNS failed to start");
  }
}

static void writeStatus(AsyncWebServerRequest* req) {
  NagSnapshot s = snapshotFn();
  JsonDocument doc;

  JsonObject tx = doc["tx"].to<JsonObject>();
  tx["compiled_in"] = s.txCompiledIn;
  tx["layout_sourced"] = s.layoutSourced;
  tx["paused"] = s.runtimePaused;
  tx["transmitting_now"] = s.transmittingNow;
  // What the device is actually capable of right now, for the banner.
  tx["can_suppress"] = s.txCompiledIn && s.layoutSourced;

  JsonObject gate = doc["gate"].to<JsonObject>();
  gate["seen"] = s.gateSeen;
  gate["hands_on_state"] = s.handsOnState;
  gate["nag_requested"] = s.nagRequested;
  gate["frames"] = s.gateFrames;
  ageOrNull(gate, "last_frame_age_ms", s.gateFrames, s.lastGateAgeMs);

  JsonObject tgt = doc["target"].to<JsonObject>();
  tgt["seen"] = s.targetSeen;
  tgt["frames"] = s.targetFrames;
  ageOrNull(tgt, "last_frame_age_ms", s.targetFrames, s.lastTargetAgeMs);

  // Read-only diagnostic: which candidate DAS_status ID is present on the bus.
  JsonArray cands = doc["gate_candidates"].to<JsonArray>();
  for (uint8_t i = 0; i < s.gateCandidateCount && i < 3; i++) {
    const auto& c = s.gateCandidates[i];
    JsonObject o = cands.add<JsonObject>();
    char idhex[8];
    snprintf(idhex, sizeof(idhex), "0x%03X", (unsigned)c.id);
    o["id"] = idhex;
    o["dbc_cited"] = c.dbcCited;
    o["seen"] = c.seen;
    o["frames"] = c.frames;
    ageOrNull(o, "last_frame_age_ms", c.frames, c.lastAgeMs);
    o["hands_on_state"] = c.handsOnState;
    o["nag_requested"] = c.nagRequested;
  }

  JsonObject can = doc["can"].to<JsonObject>();
  can["received"] = s.can.received;
  can["transmitted"] = s.can.transmitted;
  can["tx_errors"] = s.can.txErrors;
  can["missed"] = s.can.missed;
  can["bus_errors"] = s.can.busErrors;
  ageOrNull(can, "last_frame_age_ms", s.can.received, s.lastFrameAgeMs);

  doc["stale_ms"] = s.staleMs;
  doc["uptime_ms"] = s.uptimeMs;

  String out;
  serializeJson(doc, out);
  req->send(200, "application/json", out);
}

bool WebUi::begin(Snapshot snapshot, TogglePause toggle) {
  snapshotFn = snapshot;
  toggleFn = toggle;
  if (!LittleFS.begin(true)) Serial.println("[web] LittleFS mount failed");

  WiFi.mode(WIFI_AP);
  ApCredentials ap = loadApCredentials();
  if (!WiFi.softAP(ap.ssid.c_str(), ap.password.c_str())) {
    Serial.println("[web] SoftAP failed to start");
    return false;
  }
  IPAddress ip = WiFi.softAPIP();
  startNameServices(ip);
  Serial.printf("[wifi] SSID: %s\n", ap.ssid.c_str());
  Serial.printf("[wifi] password: %s%s\n", ap.password.c_str(),
                ap.customPassword ? "" : "  (public default, set OTN_AP_PASSWORD to change it)");
  Serial.printf("[web] open http://%s/ or http://%s/ (mDNS: http://%s.local/)\n", OTN_DNS_NAME,
                ip.toString().c_str(), OTN_MDNS_NAME);

  server.on("/api/status", HTTP_GET, writeStatus);

  server.on("/api/toggle", HTTP_POST, [](AsyncWebServerRequest* req) {
    bool active = toggleFn ? toggleFn() : false;
    JsonDocument doc;
    doc["active"] = active;   // true = unpaused (transmitting when the gate asks)
    doc["paused"] = !active;
    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
  });

  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");
  server.onNotFound([](AsyncWebServerRequest* req) {
#if OTN_CAPTIVE_PORTAL
    if (!isOwnHost(req)) {
      req->redirect("http://" OTN_DNS_NAME "/");
      return;
    }
#endif
    req->send(404, "text/plain", "Not found");
  });
  server.begin();
  return true;
}
