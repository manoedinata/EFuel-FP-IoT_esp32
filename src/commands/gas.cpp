#include "commands/gas.h"

#include "commands/commands.h"
#include "gas/gas.h"

static void printGas(const char* name, bool (*read)(int16_t&)) {
  int16_t raw;
  if (!read(raw)) {
    ack(name, false);
    return;
  }
  Serial.printf("EVENT %s %d %.3f\n", name, raw, gasVolts(raw));
}

static void cmdMq3(const String&) { printGas("MQ3", gasReadMq3); }
static void cmdMq135(const String&) { printGas("MQ135", gasReadMq135); }

void registerGasCommands(SerialCommand& commands) {
  gasBegin();
  commands.on("MQ3", cmdMq3);
  commands.on("MQ135", cmdMq135);
}
