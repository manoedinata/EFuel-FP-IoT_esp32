#pragma once

// Copy to include/mqtt_config.h, which git ignores, and fill it in.
// Without that file the firmware builds with MQTT off.

// EMQX Cloud: mqtts://<address>:8883. A local EMQX without TLS: mqtt://<ip>:1883.
#define MQTT_URI "mqtts://xxxxxxxx.ala.eu-central-1.emqxsl.com:8883"
#define MQTT_USERNAME "efuel-board"
#define MQTT_PASSWORD "change-me"

// Prefix of the cmd, out and status topics. Give each board its own.
#define MQTT_TOPIC "efuel/board1"
