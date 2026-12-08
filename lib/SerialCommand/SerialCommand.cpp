#include "SerialCommand.h"

bool SerialCommand::on(const char* name, Handler handler) {
  if (count_ >= kMaxCommands) return false;
  names_[count_] = name;
  handlers_[count_++] = handler;
  return true;
}

void SerialCommand::update() {
  while (io_.available()) {
    char c = io_.read();
    if (c == '\n' || c == '\r') {
      dispatch(buf_);
      buf_ = "";
    } else if (buf_.length() < kMaxLine) {
      buf_ += c;
    }
  }
}

void SerialCommand::dispatch(String line) {
  line.trim();
  if (line.isEmpty()) return;
  int sp = line.indexOf(' ');
  String name = sp < 0 ? line : line.substring(0, sp);
  String args = sp < 0 ? "" : line.substring(sp + 1);
  args.trim();
  for (size_t i = 0; i < count_; i++) {
    if (name == names_[i]) {
      handlers_[i](args);
      return;
    }
  }
  // The name is not echoed back: it could hold anything the host typed.
  io_.println("ACTION_ACK UNKNOWN ERROR");
}

static int hexValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

String SerialCommand::urlDecode(const String& in) {
  String out;
  out.reserve(in.length());
  for (size_t i = 0; i < in.length(); i++) {
    int hi, lo;
    if (in[i] == '%' && i + 2 < in.length() && (hi = hexValue(in[i + 1])) >= 0 &&
        (lo = hexValue(in[i + 2])) >= 0) {
      out += char(hi * 16 + lo);
      i += 2;
    } else {
      out += in[i];  // invalid or incomplete escape is kept literally
    }
  }
  return out;
}

String SerialCommand::urlEncode(const String& in) {
  String out;
  out.reserve(in.length());
  for (size_t i = 0; i < in.length(); i++) {
    uint8_t c = (uint8_t)in[i];
    if (c == '%' || c == ' ' || c < 0x20 || c == 0x7f) {
      char esc[4];
      snprintf(esc, sizeof(esc), "%%%02X", c);
      out += esc;
    } else {
      out += (char)c;
    }
  }
  return out;
}
