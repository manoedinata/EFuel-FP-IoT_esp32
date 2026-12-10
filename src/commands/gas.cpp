#include "commands/gas.h"

#include "board.h"
#include "commands/commands.h"
#include "gas/gas.h"

static void printGas(const char* name, bool (*read)(int16_t&)) {
  int16_t raw;
  if (!read(raw)) {
    ack(name, false);
    return;
  }
  board.printf("EVENT %s %d %.3f\n", name, raw, gasVolts(raw));
}

static void cmdMq2(const String&) { printGas("MQ2", gasReadMq2); }
static void cmdMq3(const String&) { printGas("MQ3", gasReadMq3); }
static void cmdMq5(const String&) { printGas("MQ5", gasReadMq5); }
static void cmdMq6(const String&) { printGas("MQ6", gasReadMq6); }
static void cmdMq135(const String&) { printGas("MQ135", gasReadMq135); }

void registerGasCommands(BoardCommunication& commands) {
  gasBegin();
  commands.on("MQ2", cmdMq2);
  commands.on("MQ3", cmdMq3);
  commands.on("MQ5", cmdMq5);
  commands.on("MQ6", cmdMq6);
  commands.on("MQ135", cmdMq135);
}
