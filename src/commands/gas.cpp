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

// Every sensor in one reply: over MQTT, one request per sensor costs a round trip each.
static void cmdMq(const String&) {
  static const struct {
    const char* name;
    bool (*read)(int16_t&);
  } kSensors[] = {{"MQ2", gasReadMq2},
                  {"MQ3", gasReadMq3},
                  {"MQ5", gasReadMq5},
                  {"MQ6", gasReadMq6},
                  {"MQ135", gasReadMq135}};
  String fields;
  bool any = false;
  for (const auto& sensor : kSensors) {
    int16_t raw;
    fields += String(" ") + sensor.name;
    if (sensor.read(raw)) {
      any = true;
      fields += String(" ") + raw + " " + String(gasVolts(raw), 3);
    } else {
      fields += " - -";
    }
  }
  if (any)
    board.println("EVENT MQ" + fields);
  else
    ack("MQ", false);
}

void registerGasCommands(BoardCommunication& commands) {
  gasBegin();
  commands.on("MQ", cmdMq);
  commands.on("MQ2", cmdMq2);
  commands.on("MQ3", cmdMq3);
  commands.on("MQ5", cmdMq5);
  commands.on("MQ6", cmdMq6);
  commands.on("MQ135", cmdMq135);
}
