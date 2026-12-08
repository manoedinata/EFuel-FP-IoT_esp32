#include "WifiManager.h"

#include <Preferences.h>

static const char* kPrefs = "wifi";

void WifiManager::begin(const char* hostname) {
  WiFi.setHostname(hostname);  // must come before WiFi.mode() to take effect
  WiFi.onEvent([this](arduino_event_id_t event, arduino_event_info_t info) {
    if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
      gotIp_ = true;
    } else if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
      gotIp_ = false;
      lastReason_ = info.wifi_sta_disconnected.reason;
    }
  });
  WiFi.mode(WIFI_STA);
  // The driver would also save failed credentials; we keep our own in Preferences.
  // Erase what older firmware left in the driver's store, or it auto-connects behind our back.
  WiFi.disconnect(false, true);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);

  Preferences prefs;
  prefs.begin(kPrefs, true);
  String ssid = prefs.getString("ssid", "");
  String pass = prefs.getString("pass", "");
  prefs.end();
  if (ssid.isEmpty()) {
    Serial.println("EVENT WIFI NO_SAVED");
    return;
  }
  hasSaved_ = true;
  startAttempt();
  report("CONNECTING");
  WiFi.begin(ssid.c_str(), pass.c_str());
  limitTxPower();
}

void WifiManager::connect(const String& ssid, const String& pass) {
  // Stop the driver's background retries first, or begin() fails with
  // "sta is connecting, cannot set config" and keeps the old credentials.
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false, 1000);
  delay(100);  // let the DISCONNECTED event pass before new credentials go in
  WiFi.setAutoReconnect(true);
  startAttempt();
  fromCommand_ = true;
  report("CONNECTING");
  newSsid_ = ssid;
  newPass_ = pass;
  WiFi.begin(ssid.c_str(), pass.c_str());
  limitTxPower();
}

// Full TX power makes many ESP32-C3 boards fail to associate (NOT_ASSOCED) because of
// their poor antenna design. Set after begin(), which can reset it.
void WifiManager::limitTxPower() { WiFi.setTxPower(WIFI_POWER_8_5dBm); }

void WifiManager::startAttempt() {
  gotIp_ = false;
  reported_ = false;
  lastReason_ = 0;
  pending_ = true;
  fromCommand_ = false;
  attemptStart_ = millis();
}

const char* WifiManager::reasonName() const {
  return lastReason_ ? WiFi.disconnectReasonName((wifi_err_reason_t)lastReason_)
                     : "TIMEOUT";
}

void WifiManager::update() {
  bool up = gotIp_;
  if (pending_) {
    if (up) {
      pending_ = false;
    } else if (millis() - attemptStart_ >= timeoutMs_) {
      pending_ = false;
      // the driver keeps retrying in the background; a later success prints EVENT WIFI CONNECTED
      report("FAIL_CONNECT", reasonName());
      fromCommand_ = false;
      return;
    } else {
      return;
    }
  }
  if (up == reported_) return;
  reported_ = up;
  if (up) {
    report("CONNECTED", WiFi.localIP().toString() + " " + WiFi.macAddress());
    if (!newSsid_.isEmpty()) {
      Preferences prefs;
      prefs.begin(kPrefs, false);
      bool saved = prefs.putString("ssid", newSsid_) > 0;
      if (newPass_.isEmpty())
        prefs.remove("pass");  // open network
      else
        saved = saved && prefs.putString("pass", newPass_) > 0;
      prefs.end();
      if (saved) hasSaved_ = true;
      else report("SAVE_FAIL");
      newSsid_ = newPass_ = "";
    }
    fromCommand_ = false;
  } else {
    Serial.printf("EVENT WIFI LOST %s\n", reasonName());
  }
}

void WifiManager::report(const char* status, const String& detail) const {
  Serial.printf("%s WIFI %s%s%s\n", fromCommand_ ? "ACTION_RESP" : "EVENT", status,
                detail.isEmpty() ? "" : " ", detail.c_str());
}

void WifiManager::printStatus() const {
  if (gotIp_)
    Serial.printf("ACTION_RESP WIFI CONNECTED %s %s\n", WiFi.localIP().toString().c_str(),
                  WiFi.macAddress().c_str());
  else if (pending_)
    Serial.println("ACTION_RESP WIFI CONNECTING");
  else if (!hasSaved_ && newSsid_.isEmpty())  // nothing saved and nothing tried
    Serial.println("ACTION_RESP WIFI NO_SAVED");
  else
    Serial.printf("ACTION_RESP WIFI DISCONNECTED %s\n", reasonName());
}
