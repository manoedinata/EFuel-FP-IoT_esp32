#pragma once
#include <WiFi.h>

// Station-mode WiFi. Credentials are saved to NVS (Preferences "wifi") only after a
// successful connect, and reused on boot.
// Reports on Serial with ACTION_RESP (reply to connect()) or EVENT lines; see
// contracts/UART-Command.md.
class WifiManager {
 public:
  explicit WifiManager(uint32_t timeoutMs = 15000) : timeoutMs_(timeoutMs) {}
  void begin(const char* hostname);
  void connect(const String& ssid, const String& pass);
  void update();  // call every loop
  bool isConnected() const { return gotIp_; }
  void printStatus() const;  // one ACTION_RESP WIFI line with the current state

 private:
  void startAttempt();
  void limitTxPower();
  const char* reasonName() const;
  void report(const char* status, const String& detail = "") const;

  String newSsid_, newPass_;  // saved once this attempt gets an IP
  uint32_t timeoutMs_;
  uint32_t attemptStart_ = 0;
  bool pending_ = false;      // waiting for the result of a connect attempt
  bool fromCommand_ = false;  // current attempt was requested by connect()
  bool reported_ = false;  // connection state last printed
  bool hasSaved_ = false;  // a network is saved in Preferences
  // written from the WiFi event task, read in loop()
  volatile bool gotIp_ = false;
  volatile uint8_t lastReason_ = 0;
};
