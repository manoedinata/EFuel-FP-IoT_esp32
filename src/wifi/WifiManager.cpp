#include "wifi/WifiManager.h"

#include <BoardCommunication.h>
#include <Preferences.h>
#include <esp_wifi.h>

#include "board.h"

static const char* kPrefs = "wifi";
static const uint32_t kScanTimeoutMs = 15000;
static const uint32_t kScanIntervalMs = 10000;  // gap between background sweeps

static const char* authName(wifi_auth_mode_t mode) {
  switch (mode) {
    case WIFI_AUTH_OPEN: return "OPEN";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA_PSK";
    case WIFI_AUTH_WPA2_PSK: return "WPA2_PSK";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA_WPA2_PSK";
    case WIFI_AUTH_ENTERPRISE: return "ENTERPRISE";
    case WIFI_AUTH_WPA3_PSK: return "WPA3_PSK";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2_WPA3_PSK";
    case WIFI_AUTH_WAPI_PSK: return "WAPI_PSK";
    default: return "UNKNOWN";
  }
}

void WifiManager::begin(const char* hostname) {
  WiFi.setHostname(hostname);  // must come before WiFi.mode() to take effect
  WiFi.onEvent([this](arduino_event_id_t event, arduino_event_info_t info) {
    if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
      gotIp_ = true;
    } else if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
      gotIp_ = false;
      // STA_LEAVING is what the driver reports for the disconnects this class asks for itself,
      // in begin(), connect() and before a scan. Recording it would hide the real last reason.
      // shortcut: an AP that deauthenticates us with that same reason is therefore not
      // reported either. Revisit if a host ever acts on the reason token.
      if (info.wifi_sta_disconnected.reason != WIFI_REASON_STA_LEAVING)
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
  txMax_ = prefs.getBool("txmax", false);
  prefs.end();
  if (ssid.isEmpty()) return;
  hasSaved_ = true;
  startAttempt();
  WiFi.begin(ssid.c_str(), pass.c_str());
  applyTxPower();
}

void WifiManager::connect(const String& ssid, const String& pass) {
  // Stop the driver's background retries first, or begin() fails with
  // "sta is connecting, cannot set config" and keeps the old credentials.
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false, 1000);
  delay(100);  // let the DISCONNECTED event pass before new credentials go in
  WiFi.setAutoReconnect(true);
  startAttempt();
  newSsid_ = ssid;
  newPass_ = pass;
  WiFi.begin(ssid.c_str(), pass.c_str());
  applyTxPower();
}

// The host wants the station off. The driver would otherwise keep retrying forever, and a
// scan in flight would rejoin at the end of its sweep.
void WifiManager::disconnect() {
  hostOff_ = true;
  pending_ = false;
  scanResume_ = false;       // nothing to rejoin: the host asked to stay off
  newSsid_ = newPass_ = "";  // an attempt still in flight must not be saved if it lands
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
}

// Full TX power makes many ESP32-C3 boards fail to associate (NOT_ASSOCED) because of their
// poor antenna design, so the default is 8.5 dBm. Set after begin(), which can reset it.
void WifiManager::applyTxPower() {
  WiFi.setTxPower(txMax_ ? WIFI_POWER_19_5dBm : WIFI_POWER_8_5dBm);
}

void WifiManager::setTxPowerMax(bool max) {
  txMax_ = max;
  applyTxPower();
  Preferences prefs;
  prefs.begin(kPrefs, false);
  prefs.putBool("txmax", max);
  prefs.end();
}

void WifiManager::printTxPower() const {
  // getTxPower() counts quarter dBm.
  board.printf("EVENT WIFI_TXPOWER %s %.2f\n", txMax_ ? "MAX" : "LOW",
               (int)WiFi.getTxPower() / 4.0f);
}

void WifiManager::startAttempt() {
  hostOff_ = false;
  gotIp_ = false;
  lastReason_ = 0;
  pending_ = true;
  saveFailed_ = false;
  attemptStart_ = millis();
}

const char* WifiManager::reasonName() const {
  return lastReason_ ? WiFi.disconnectReasonName((wifi_err_reason_t)lastReason_) : "TIMEOUT";
}

void WifiManager::setScanMode(bool on) {
  scanMode_ = on;
  if (on) {
    scanNow();
    return;
  }
  if (scanning_) {
    esp_wifi_scan_stop();
    WiFi.scanDelete();
    scanning_ = false;
  }
  rejoinAfterScan();
  hasScan_ = false;  // do not serve a list from before the mode was switched off
  scanFailed_ = false;
  scanCount_ = 0;
}

void WifiManager::scanNow() {
  if (scanning_) return;
  // esp_wifi_scan_start refuses with ESP_ERR_WIFI_STATE while the station is associating, and
  // setAutoReconnect keeps it associating forever when the saved network is out of reach, so a
  // scan would never run. Leave that retry loop first, and rejoin once the sweep is over.
  // hostOff_ leaves the station idle already, and rejoining after the sweep would undo
  // the disconnect the host asked for.
  if (!gotIp_ && !scanResume_ && !hostOff_) {
    scanResume_ = true;
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false, false);
    delay(100);  // let the DISCONNECTED event land before the scan starts
  }
  // Async: a blocking scan takes seconds, which would stall loop() and the heartbeat.
  if (WiFi.scanNetworks(true) == WIFI_SCAN_FAILED) {
    scanFailed_ = true;
    scanDoneAt_ = millis();
    rejoinAfterScan();
    return;
  }
  scanning_ = true;
  scanStart_ = millis();
}

// Undoes what scanNow() did to get the radio free.
void WifiManager::rejoinAfterScan() {
  if (!scanResume_) return;
  scanResume_ = false;
  WiFi.setAutoReconnect(true);
  if (hasSaved_ || !newSsid_.isEmpty()) {
    WiFi.begin();  // the credentials are still in the driver's config, in RAM
    applyTxPower();
  }
}

void WifiManager::pollScan() {
  if (!scanning_) {
    // Never interrupt an attempt the host is waiting on: defer the sweep instead.
    if (scanMode_ && !pending_ && millis() - scanDoneAt_ >= kScanIntervalMs) scanNow();
    return;
  }
  int16_t found = WiFi.scanComplete();
  if (found == WIFI_SCAN_RUNNING) {
    if (millis() - scanStart_ < kScanTimeoutMs) return;
    esp_wifi_scan_stop();
    found = WIFI_SCAN_FAILED;
  }
  scanning_ = false;
  scanDoneAt_ = millis();
  if (found < 0)
    scanFailed_ = true;
  else
    cacheScan(found);
  WiFi.scanDelete();
  rejoinAfterScan();
}

// Keeps the strongest kMaxScanAps networks, one entry per name, strongest first.
void WifiManager::cacheScan(int16_t found) {
  scanCount_ = 0;
  for (int16_t i = 0; i < found; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;  // hidden: a scan gives no name to pass to WIFI_CONNECT
    int32_t rssi = WiFi.RSSI(i);
    const char* auth = authName(WiFi.encryptionType(i));

    size_t same = scanCount_;  // the same name from a second access point of one mesh
    for (size_t j = 0; j < scanCount_; j++)
      if (scan_[j].ssid == ssid) same = j;
    if (same < scanCount_) {
      if (rssi > scan_[same].rssi) {
        scan_[same].rssi = rssi;
        scan_[same].auth = auth;
      }
      continue;
    }

    if (scanCount_ < kMaxScanAps) {
      scan_[scanCount_++] = {ssid, rssi, auth};
      continue;
    }
    size_t weakest = 0;  // the cache is full: drop the weakest if this one beats it
    for (size_t j = 1; j < kMaxScanAps; j++)
      if (scan_[j].rssi < scan_[weakest].rssi) weakest = j;
    if (rssi > scan_[weakest].rssi) scan_[weakest] = {ssid, rssi, auth};
  }
  for (size_t i = 1; i < scanCount_; i++) {  // insertion sort, strongest first
    ScanEntry entry = scan_[i];
    size_t j = i;
    for (; j > 0 && scan_[j - 1].rssi < entry.rssi; j--) scan_[j] = scan_[j - 1];
    scan_[j] = entry;
  }
  hasScan_ = true;
  scanFailed_ = false;
}

void WifiManager::printScan() const {
  if (!hasScan_) {
    if (scanning_)
      board.println("EVENT WIFI_SCAN SCANNING");
    else if (scanFailed_)
      board.println("EVENT WIFI_SCAN FAILED");
    else
      board.println("EVENT WIFI_SCAN OFF");
    return;
  }
  board.printf("EVENT WIFI_SCAN RESULT %u %lu", scanCount_,
               (unsigned long)(millis() - scanDoneAt_));
  for (size_t i = 0; i < scanCount_; i++)
    board.printf(" %s %ld %s", BoardCommunication::urlEncode(scan_[i].ssid).c_str(), scan_[i].rssi,
                 scan_[i].auth);
  board.println();
}

void WifiManager::update() {
  pollScan();
  // Nothing is printed here: the state goes out only when the host polls for it.
  if (pending_ && (gotIp_ || millis() - attemptStart_ >= timeoutMs_)) {
    pending_ = false;  // on timeout the driver keeps retrying in the background
  }
  // Also covers a success that arrives after the attempt timed out.
  if (gotIp_ && !newSsid_.isEmpty()) saveNetwork();
}

void WifiManager::saveNetwork() {
  Preferences prefs;
  prefs.begin(kPrefs, false);
  bool saved = prefs.putString("ssid", newSsid_) > 0;
  if (newPass_.isEmpty())
    prefs.remove("pass");  // open network
  else
    saved = saved && prefs.putString("pass", newPass_) > 0;
  prefs.end();
  if (saved)
    hasSaved_ = true;
  else
    saveFailed_ = true;  // reported as a SAVE_FAIL field on the status line
  newSsid_ = newPass_ = "";
}

void WifiManager::printStatus() const {
  if (gotIp_)
    board.printf("EVENT WIFI_CONNECT CONNECTED %s %s%s\n", WiFi.localIP().toString().c_str(),
                 WiFi.macAddress().c_str(), saveFailed_ ? " SAVE_FAIL" : "");
  else if (hostOff_)
    board.println("EVENT WIFI_CONNECT OFF");
  else if (pending_)
    board.println("EVENT WIFI_CONNECT CONNECTING");
  else if (!hasSaved_ && newSsid_.isEmpty())  // nothing saved and nothing tried
    board.println("EVENT WIFI_CONNECT NO_SAVED");
  else
    board.printf("EVENT WIFI_CONNECT DISCONNECTED %s\n", reasonName());
}
