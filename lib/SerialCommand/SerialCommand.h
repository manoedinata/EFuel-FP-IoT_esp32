#pragma once
#include <Arduino.h>

// Line-based UART commands: "NAME arg arg...". Handler gets the text after NAME.
class SerialCommand {
 public:
  using Handler = void (*)(const String& args);

  explicit SerialCommand(Stream& io) : io_(io) {}
  bool on(const char* name, Handler handler);  // false when the table is full
  void update();                               // call every loop

  // Decode %XX escapes (e.g. %20 = space) so argument values can hold spaces.
  // Other characters, including '+' and '#', stay as typed.
  static String urlDecode(const String& in);

  // Escape a value for a reply field: space, '%' and control characters.
  // Control characters must go, or an SSID holding a newline would forge a reply line.
  static String urlEncode(const String& in);

 private:
  static constexpr size_t kMaxCommands = 16;
  static constexpr size_t kMaxLine = 128;

  void dispatch(String line);

  Stream& io_;
  String buf_;
  const char* names_[kMaxCommands] = {};
  Handler handlers_[kMaxCommands] = {};
  size_t count_ = 0;
};
