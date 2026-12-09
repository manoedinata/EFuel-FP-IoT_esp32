#pragma once
#include <WiFi.h>

// Station-mode WiFi. Credentials are saved to NVS (Preferences "wifi") only after a
// successful connect, and reused on boot.
// Prints nothing on its own: the host polls printStatus() and printScan().
// See contracts/UART-Command.md.
class WifiManager {
 public:
  explicit WifiManager(uint32_t timeoutMs = 15000) : timeoutMs_(timeoutMs) {}
  void begin(const char* hostname);
  void connect(const String& ssid, const String& pass);
  // Drops the link and stops the driver's retries. The saved network stays in NVS, so a
  // reboot connects again; only connect() or a reboot undoes this.
  void disconnect();
  void update();  // call every loop
  bool isConnected() const { return gotIp_; }
  void printStatus() const;  // one EVENT WIFI_CONNECT line with the current state

  // Scanning runs in the background and caches its result, so printScan() can
  // answer a request in one line without waiting for the radio.
  void setScanMode(bool on);  // on: sweep now and again every kScanIntervalMs
  void scanNow();             // one sweep, whatever the mode; ignored while one runs
  void printScan() const;     // one EVENT WIFI_SCAN line with the cached list
  bool isScanning() const { return scanning_; }

  // Radio transmit power, kept in NVS so it survives a reboot. Low (8.5 dBm) is the default,
  // because full power stops some ESP32-C3 boards associating at all; max (19.5 dBm) reaches
  // further and is what a distant access point needs.
  void setTxPowerMax(bool max);
  void printTxPower() const;  // one EVENT WIFI_TXPOWER line

 private:
  static constexpr size_t kMaxScanAps = 16;  // bounds the length of one reply line

  struct ScanEntry {
    String ssid;
    int32_t rssi;
    const char* auth;
  };

  void startAttempt();
  void saveNetwork();
  void pollScan();
  void rejoinAfterScan();
  void cacheScan(int16_t found);
  void applyTxPower();
  const char* reasonName() const;

  String newSsid_, newPass_;  // saved once this attempt gets an IP
  uint32_t timeoutMs_;
  uint32_t attemptStart_ = 0;
  bool pending_ = false;     // waiting for the result of a connect attempt
  bool saveFailed_ = false;  // the last connect could not write Preferences
  bool hasSaved_ = false;    // a network is saved in Preferences
  bool hostOff_ = false;     // the host asked to stay off the network
  bool txMax_ = false;       // full transmit power instead of the 8.5 dBm default
  bool scanMode_ = false;    // periodic sweeps, switched by WIFI_SCAN ON/OFF
  bool scanning_ = false;    // a sweep is in flight
  bool scanFailed_ = false;  // the last sweep gave no result
  bool hasScan_ = false;     // the cache below holds a result
  bool scanResume_ = false;  // the station was taken out of its retry loop to let a scan run
  uint32_t scanStart_ = 0;
  uint32_t scanDoneAt_ = 0;
  uint8_t scanCount_ = 0;
  ScanEntry scan_[kMaxScanAps];
  // written from the WiFi event task, read in loop()
  volatile bool gotIp_ = false;
  volatile uint8_t lastReason_ = 0;
};
