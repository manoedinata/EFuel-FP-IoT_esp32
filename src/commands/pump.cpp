#include "commands/pump.h"

#include "board.h"
#include "commands/commands.h"
#include "pump/pump.h"

static const long kMaxSeconds = 600;

static void cmdPump(const String& args) {
  long seconds = 0;
  if (args.startsWith("ON ")) {
    String limit = args.substring(3);
    seconds = limit.toInt();
    // toInt() reads "12abc" as 12, so the number must also print back as it was typed.
    if (seconds < 1 || seconds > kMaxSeconds || String(seconds) != limit) {
      ack("PUMP", false);
      return;
    }
  } else if (args != "ON" && args != "OFF") {
    ack("PUMP", false);
    return;
  }
  pumpSet(args != "OFF", seconds);
  ack("PUMP", true);
}

void printPumpStatus() { board.printf("EVENT PUMP %s\n", pumpIsOn() ? "ON" : "OFF"); }

void registerPumpCommands(BoardCommunication& commands) {
  pumpBegin();
  commands.on("PUMP", cmdPump);
}
