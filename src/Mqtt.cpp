// Prerequisites for ClockWork.h (pulled in by Mqtt.h), which is not yet
// self-contained: include the types it relies on first, matching the unity
// build's include order.
#include "WordClockState.h"
#include "WordClockTypes/ClockType.hpp"

#include "Mqtt.h"

#include "Led.h"
#include "Modes/ModeTable.h"
#include "TelnetLog.h"
#include "WebPageAdapter.h"
#include "WordClock.h"
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFiClient.h>

#ifdef ESP8266
#include <ESP8266WiFi.h>
#elif defined(ESP32)
#include <WiFi.h>
#include <esp_system.h>
#endif

// EEPROMAnything.h defines its functions in the header (still part of the unity
// build), so it cannot be included in a second TU without multiple definitions.
// Mqtt only needs eeprom::write(); forward-declare it and let the linker
// resolve to the single definition in the WordClock.cpp translation unit.
namespace eeprom {
void write();
}

extern Led led;
extern WiFiClient client;
extern ClockType *usedClockType;

#define HOMEASSISTANT_DISCOVERY_TOPIC "homeassistant"

#define RETRY_INTERVALL_WITHIN_5_MINUTES 15000 // 15 Seconds
#define MAX_RETRIES_WITHIN_5_MINUTES 20

#define RETRY_INTERVALL 3600000 // 1 Hour

// Static PubSubClient callbacks need a way back to the single Mqtt instance.
Mqtt *mqttInstance = nullptr;

PubSubClient mqttClient(client);

static String topic(const char *suffix) {
    return String(G.mqtt.topic) + "/" + suffix;
}

static void broadcastToWeb(JsonDocument &doc) {
    char buffer[200];
    size_t length = serializeJson(doc, buffer);
    webSocket.broadcastTXT(buffer, length);
}

template <typename T>
static void broadcastToWeb(const char *command, const char *key, T value) {
    StaticJsonDocument<200> doc;
    doc["command"] = command;
    doc[key] = value;
    broadcastToWeb(doc);
}

// Keep inbound payloads bounded; PubSubClient's default buffer is smaller, but
// discovery raises it and callbacks should still avoid variable-length stacks.
static constexpr unsigned int MQTT_MAX_PAYLOAD_LENGTH = 2048;
static constexpr size_t MQTT_JSON_CAPACITY =
    JSON_OBJECT_SIZE(8) + JSON_ARRAY_SIZE(MAX_ROW_SIZE * MAX_COL_SIZE) + 512;
static constexpr size_t MQTT_PLAIN_PAYLOAD_LENGTH = 32;

static constexpr int32_t MQTT_CONNECT_TIMEOUT_MS = 2000;

static const char *mqttFailure = "disconnected";

static const char *failureForState(int state) {
    switch (state) {
    case MQTT_CONNECT_BAD_CREDENTIALS:
        return "bad-credentials";
    case MQTT_CONNECT_UNAUTHORIZED:
        return "unauthorized";
    case MQTT_CONNECT_BAD_CLIENT_ID:
        return "bad-client-id";
    case MQTT_CONNECT_BAD_PROTOCOL:
    case MQTT_CONNECT_UNAVAILABLE:
        return "refused";
    default:
        return "unreachable";
    }
}

static const char *resetReason() {
#ifdef ESP32
    switch (esp_reset_reason()) {
    case ESP_RST_POWERON:
        return "power-on";
    case ESP_RST_EXT:
        return "external";
    case ESP_RST_SW:
        return "software";
    case ESP_RST_PANIC:
        return "panic";
    case ESP_RST_INT_WDT:
        return "interrupt-watchdog";
    case ESP_RST_TASK_WDT:
        return "task-watchdog";
    case ESP_RST_WDT:
        return "other-watchdog";
    case ESP_RST_DEEPSLEEP:
        return "deep-sleep";
    case ESP_RST_BROWNOUT:
        return "brownout";
    case ESP_RST_SDIO:
        return "sdio";
    default:
        return "unknown";
    }
#else
    return "unknown";
#endif
}

static bool connectToBroker() {
    if (client.connected()) {
        return true;
    }

    IPAddress brokerIp;
#ifdef ESP8266
    const int resolved =
        WiFi.hostByName(G.mqtt.serverAdress, brokerIp, MQTT_CONNECT_TIMEOUT_MS);
#else
    const int resolved = WiFi.hostByName(G.mqtt.serverAdress, brokerIp);
#endif
    if (resolved != 1) {
        logger.println("MQTT: DNS lookup for broker failed");
        mqttFailure = "server-not-found";
        return false;
    }

#ifdef ESP8266
    client.setTimeout(MQTT_CONNECT_TIMEOUT_MS);
    const bool ok = client.connect(brokerIp, G.mqtt.port);
#else
    const bool ok =
        client.connect(brokerIp, G.mqtt.port, MQTT_CONNECT_TIMEOUT_MS);
#endif
    if (!ok) {
        logger.println("MQTT: Connection to broker failed");
        mqttFailure = "unreachable";
    }
    return ok;
}

// Home Assistant's birth message: HA publishes this when it (re)starts, the cue
// to re-announce discovery and state.
#define HOMEASSISTANT_STATUS_TOPIC HOMEASSISTANT_DISCOVERY_TOPIC "/status"

// Stream a retained JSON document to the broker without a full-payload buffer.
// PubSubClient only needs room for the header and topic, so discovery configs
// can exceed the configured buffer size.
static bool publishJsonStream(const String &topic, const JsonDocument &doc) {
    if (doc.overflowed()) {
        logger.print("MQTT: Discovery document overflowed for topic ");
        logger.println(topic);
        return false;
    }
    size_t len = measureJson(doc);
    if (!mqttClient.beginPublish(topic.c_str(), len, true)) {
        logger.print("MQTT: Failed to begin discovery publish on ");
        logger.println(topic);
        return false;
    }
    serializeJson(doc, mqttClient);
    return mqttClient.endPublish();
}

static bool publishCapabilityJson(const String &topic,
                                  const JsonDocument &doc) {
    static constexpr size_t MAX_CAPABILITY_PAYLOAD_LENGTH = 1200;
    if (doc.overflowed()) {
        logger.println("MQTT: Capability document overflowed");
        return false;
    }
    const size_t length = measureJson(doc);
    if (length > MAX_CAPABILITY_PAYLOAD_LENGTH) {
        logger.println("MQTT: Capability payload exceeds safe limit");
        return false;
    }
    String payload;
    if (!payload.reserve(length + 1)) {
        logger.println("MQTT: Failed to allocate capability payload");
        return false;
    }
    serializeJson(doc, payload);
    const bool published = mqttClient.publish(topic.c_str(), payload.c_str(), true);
    if (!published)
        logger.println("MQTT: Failed to publish capability topic");
    delay(5);
    return published;
}

static String discoveryTopic(const char *platform, const String &node) {
    return String(HOMEASSISTANT_DISCOVERY_TOPIC) + "/" + platform + "/" + node +
           "/config";
}

static String macDiscoveryNode() {
    String node = WiFi.macAddress();
    node.replace(":", "");
    return node;
}

static void beginDiscovery(JsonDocument &doc, const String &deviceId) {
    doc.clear();
    doc["avty_t"] = topic("availability");
    doc["pl_avail"] = "online";
    doc["pl_not_avail"] = "offline";

    JsonObject device = doc.createNestedObject("dev");
    device.createNestedArray("ids").add(deviceId);
    JsonArray macConnection =
        device.createNestedArray("cns").createNestedArray();
    macConnection.add("mac");
    macConnection.add(deviceId);
    device["name"] = String(G.mqtt.clientId);
    device["sw"] = VERSION;
    device["mdl"] = "Word Clock";
    device["mf"] = "ESPWortuhr";
    device["cu"] = "http://" + WiFi.localIP().toString();

    JsonObject origin = doc.createNestedObject("o");
    origin["name"] = "ESPWortuhr";
    origin["sw"] = VERSION;
    origin["url"] = "https://github.com/ESPWortuhr/Wortuhr";
}

// Publish a diagnostic sensor entity config. Keys are the Home Assistant short
// forms (dev_cla=device_class, etc.). A null argument omits its key. The id
// doubles as the unique_id and discovery node suffix so both stay stable.
static void publishDiagSensor(JsonDocument &doc, const String &deviceId,
                              const String &node, const char *id,
                              const char *name, const char *deviceClass,
                              const char *unit, const char *icon,
                              const char *stateClass,
                              const char *valueTemplate) {
    beginDiscovery(doc, deviceId);
    doc["uniq_id"] = deviceId + "_" + id;
    doc["name"] = name;
    if (deviceClass)
        doc["dev_cla"] = deviceClass;
    if (unit)
        doc["unit_of_meas"] = unit;
    if (icon)
        doc["ic"] = icon;
    if (stateClass)
        doc["stat_cla"] = stateClass;
    doc["ent_cat"] = "diagnostic";
    doc["stat_t"] = topic("diagnostics");
    doc["val_tpl"] = valueTemplate;
    publishJsonStream(discoveryTopic("sensor", node + "_" + id), doc);
}

// Clear a retained discovery config that this firmware no longer publishes, so
// it does not leave stale or duplicate entities in Home Assistant.
static void clearDiscovery(const char *platform, const String &node) {
    mqttClient.publish(discoveryTopic(platform, node).c_str(), "", true);
}

static constexpr uint32_t DISCOVERY_MIGRATION_DELAY_MS = 1000;
static bool discoveryMigrated = false;
static bool discoveryMigrationPending = false;
static uint32_t discoveryMigrationStartedAt = 0;

static void clearRetiredDiscovery() {
    String node = macDiscoveryNode();
    clearDiscovery("device", node);
    clearDiscovery("light", String(G.mqtt.topic) + "/light");
    clearDiscovery("sensor", node + "_adc_value");
    clearDiscovery("sensor", node + "_adc_raw");
}

// Home Assistant "select" entities exchange human-readable labels, while the
// firmware stores small integers. These tables map between the two so no Jinja
// templates are needed in discovery. Special-event transitions (Birthday / New
// Year, enum 97-99) are intentionally omitted: they auto-trigger by date.
struct LabeledValue {
    const char *label;
    uint8_t value;
};

#define LABELED_VALUE_COUNT(table) (sizeof(table) / sizeof((table)[0]))

static const LabeledValue TRANSITION_TYPES[] = {
    {"Off", 0},         {"Roll Up", 1}, {"Roll Down", 2}, {"Shift Left", 3},
    {"Shift Right", 4}, {"Fade", 5},    {"Laser", 6},     {"Matrix Rain", 7},
    {"Balls", 8},       {"Fire", 9},    {"Snake", 10},    {"Random", 11},
    {"Rotation", 12}};

static const LabeledValue TRANSITION_COLORIZE[] = {
    {"Off", 0}, {"Gradient", 1}, {"Random", 2}};

static const LabeledValue TRANSITION_DURATION[] = {
    {"Short", 1}, {"Medium", 2}, {"Long", 3}};

static const LabeledValue SYMBOLS[] = {
    {"Heart", HEART}, {"Smiley", SMILEY}, {"Note", NOTE}, {"Snow", SNOW},
    {"Mail", MAIL},   {"Bell", BELL},     {"Stop", STOP}, {"Standby", STBY}};

// Return the label for a stored value, or fallback if the value is unknown.
static const char *labelForValue(const LabeledValue *table, size_t count,
                                 uint8_t value, const char *fallback) {
    for (size_t i = 0; i < count; i++) {
        if (table[i].value == value)
            return table[i].label;
    }
    return fallback;
}

// Resolve an incoming label to its stored value. Returns false (and leaves out
// untouched) when the label is not in the table, so callers can ignore it.
static bool valueForLabel(const LabeledValue *table, size_t count,
                          const char *label, uint8_t &out) {
    for (size_t i = 0; i < count; i++) {
        if (strcmp(table[i].label, label) == 0) {
            out = table[i].value;
            return true;
        }
    }
    return false;
}

// Publish a "select" entity config (options list with label<->value mapping)
// as a config entity.
static void publishSelect(JsonDocument &doc, const String &deviceId,
                          const String &node, const char *id, const char *name,
                          const char *icon, const LabeledValue *table,
                          size_t count) {
    beginDiscovery(doc, deviceId);
    doc["uniq_id"] = deviceId + "_" + id;
    doc["name"] = name;
    if (icon)
        doc["ic"] = icon;
    doc["ent_cat"] = "config";
    doc["stat_t"] = topic(id) + "/state";
    doc["cmd_t"] = topic(id) + "/set";
    JsonArray options = doc.createNestedArray("options");
    for (size_t i = 0; i < count; i++)
        options.add(table[i].label);
    publishJsonStream(discoveryTopic("select", node + "_" + id), doc);
}

// Register the instance used by PubSubClient's static callback hook.
Mqtt::Mqtt(ClockWork &cw) : clockWork(cw) { mqttInstance = this; }

Mqtt::~Mqtt() {
    if (mqttInstance == this) {
        mqttInstance = nullptr;
    }
}

//------------------------------------------------------------------------------
// Helper Functions
//------------------------------------------------------------------------------

/* Description:

This function processes the Home Assistant JSON light "state" key. Only valid
ON/OFF values are applied and echoed back; malformed values are ignored.

Input:

const JsonDocument &doc: The JSON document containing the "state" key.

Output:

None
*/

bool Mqtt::processState(const JsonDocument &doc) {
    if (doc.containsKey("state")) {
        const char *state = doc["state"] | "";
        bool stateChanged = false;
        if (!strcmp(state, "ON")) {
            logger.println("MQTT: Turning ON");
            led.setState(true);
            stateChanged = true;
        } else if (!strcmp(state, "OFF")) {
            logger.println("MQTT: Turning OFF");
            led.setState(false);
            stateChanged = true;
        }
        if (stateChanged)
            sendMQTTUpdate();
        return stateChanged;
    }
    return false;
}

//------------------------------------------------------------------------------

/* Description:

This function processes the Home Assistant JSON light "effect" key. Unknown
effect names are ignored so stale or malformed MQTT commands do not change the
clock mode.

Input:

const JsonDocument &doc: The JSON document containing the "effect" key.

Output:

None
*/

bool Mqtt::processEffect(const JsonDocument &doc) {
    if (doc.containsKey("effect")) {
        const ModeEntry *mode = findModeByName(doc["effect"] | "");
        if (mode == nullptr) {
            return false;
        }
        G.prog = mode->command;
        G.progInit = true;
        parametersChanged = true;
        sendMQTTUpdate();
        return true;
    }
    return false;
}

bool Mqtt::processSymbol(const JsonDocument &doc) {
    if (!doc.containsKey("symbol"))
        return true;
    if (!doc["symbol"].is<const char *>()) {
        logger.println("MQTT: Symbol name must be a string");
        return false;
    }

    const char *name = doc["symbol"].as<const char *>();
    if (doc.containsKey("leds")) {
        if (!doc["leds"].is<JsonArrayConst>()) {
            logger.println("MQTT: 'leds' must be an array of logical indices");
            return false;
        }
        JsonArrayConst leds = doc["leds"].as<JsonArrayConst>();
        if (leds.size() == 0) {
            BitmapSymbol builtin;
            const bool isBuiltin = CustomSymbols::findBuiltin(name, builtin);
            if (!customSymbols.remove(name))
                return false;
            customSymbols.select(isBuiltin ? name : "Heart");
        } else if (!usedClockType) {
            logger.println("MQTT: Matrix layout is not initialized");
            return false;
        } else if (!customSymbols.upsert(name, leds,
                                         usedClockType->rowsWordMatrix(),
                                         usedClockType->colsWordMatrix())) {
            return false;
        }
        if (mqttInstance)
            mqttInstance->sendSymbolCapabilities();
    } else if (!customSymbols.select(name)) {
        logger.print("MQTT: Unknown symbol without LED data: ");
        logger.println(name);
        return false;
    }

    G.prog = COMMAND_MODE_SYMBOL;
    G.progInit = true;
    parametersChanged = true;
    return true;
}

//------------------------------------------------------------------------------

/* Description:

This function processes the "scrolling_text" key. The text is always copied with
the destination buffer size because Home Assistant text entities can send longer
payloads than the clock can store.

Input:

const JsonDocument &doc: The JSON document containing the "scrolling_text" key.

Output:

None
*/

void Mqtt::processScrollingText(const JsonDocument &doc) {
    if (doc.containsKey("scrolling_text")) {
        strlcpy(G.scrollingText, doc["scrolling_text"] | "",
                sizeof(G.scrollingText));

        if (G.prog == COMMAND_MODE_SCROLLINGTEXT)
            G.progInit = true;

        broadcastToWeb("scrolltext", "scrolling_text", G.scrollingText);
    }
}

//------------------------------------------------------------------------------

/* Description:

This function processes the Home Assistant JSON light "color" key. Color changes
are applied only when both HS components are present; brightness is left
unchanged.

Input:

const JsonDocument &doc: The JSON document containing the "color" key.

Output:

None
*/

bool Mqtt::processColor(const JsonDocument &doc) {
    JsonObjectConst color = doc["color"];
    if (!color.isNull() && color.containsKey("h") && color.containsKey("s")) {
        // Convert values from Home Assistant (0-360 for Hue, 0-100 for
        // Saturation) to clock format (0-1 for both)
        float h = constrain(color["h"].as<float>(), 0, 360) / 360.0f;
        float s = constrain(color["s"].as<float>(), 0, 100) / 100.0f;

        // Keep current brightness
        G.color[Foreground] = HsbColor(h, s, G.color[Foreground].B);
        parametersChanged = true;
        sendMQTTUpdate();
        return true;
    }
    return false;
}

//------------------------------------------------------------------------------

/* Description:

This function processes the Home Assistant JSON light "brightness" key. Values
are clamped to the 0-255 MQTT light range before being normalized to the clock's
0.0-1.0 brightness value.

Input:

const JsonDocument &doc: The JSON document containing the "brightness" key.

Output:

None
*/

bool Mqtt::processBrightness(const JsonDocument &doc) {
    if (doc.containsKey("brightness")) {
        // Manual brightness commands must not fight the ambient-light loop.
        if (G.autoBrightEnabled) {
            logger.println("MQTT: Ignoring brightness change - auto brightness "
                           "is enabled");
            return false;
        }

        int rawBrightness = constrain(doc["brightness"] | 0, 0, 255);
        float brightness = float(rawBrightness) / 255.0f;
        brightness = max(0.0f, min(1.0f, brightness));

        // Set brightness directly
        G.color[Foreground] =
            HsbColor(G.color[Foreground].H, G.color[Foreground].S, brightness);
        G.color[GradientEnd].B = brightness;
        if (G.prog == COMMAND_MODE_SCROLLINGTEXT ||
            G.prog == COMMAND_MODE_RAINBOWCYCLE ||
            G.prog == COMMAND_MODE_RAINBOW || G.prog == COMMAND_MODE_SYMBOL)
            G.effectBri = round(brightness * 100.0f);
        logger.print("MQTT: Setting manual brightness: ");
        logger.println(brightness);

        parametersChanged = true;
        sendMQTTUpdate();
        return true;
    }
    return false;
}

void Mqtt::processSpeed(const JsonDocument &doc) {
    if (!doc.containsKey("speed"))
        return;
    if (!doc["speed"].is<int>()) {
        logger.println("MQTT: Speed must be an integer from 1 to 10");
        return;
    }
    const int speed = doc["speed"].as<int>();
    if (speed < EFFECT_SPEED_MIN || speed > EFFECT_SPEED_MAX) {
        logger.println("MQTT: Speed outside range 1 to 10");
        return;
    }
    if (G.effectSpeed != speed) {
        G.effectSpeed = speed;
        G.progInit = true;
        parametersChanged = true;
        eeprom::write();
    }
    mqttClient.publish((topic("effect_speed/state")).c_str(),
                       String(G.effectSpeed).c_str(), true);
}

//------------------------------------------------------------------------------

/* Description:

This function checks if a character array representing an MQTT user is empty. An
MQTT user is considered empty if it contains only null characters ('\0') up to
the specified length.

Input:

None
Output:

true if the MQTT user array is empty.
false if the MQTT user array is not empty.
*/

/* static */ bool Mqtt::checkIfMqttUserIsEmpty() {
    for (uint8_t i = 0; i < PAYLOAD_LENGTH; i++) {
        if (G.mqtt.user[i] != '\0' && !isSpace(G.mqtt.user[i])) {
            return false; // Array is not empty
        }
    }
    return true; // Array is empty
}

//------------------------------------------------------------------------------

/* Description:

This function initializes an MQTT client connection on an ESP8266 device using
the PubSubClient library. It sets up the MQTT client with the provided MQTT
server address, port, client ID, and other optional parameters such as user
credentials and topic subscription.

Input:

None
Output:

None
*/

void Mqtt::init() {
    if (!mqttClient.setBufferSize(MQTT_MAX_PAYLOAD_LENGTH))
        logger.println("MQTT: Failed to allocate command buffer");
    mqttClient.setServer(G.mqtt.serverAdress, G.mqtt.port);
    mqttClient.setCallback(callback);

    // Configure LWT (Last Will and Testament)
    String availabilityTopic = topic("availability");

    if (!isConnected()) {
        if (!connectToBroker()) {
            return;
        }

        bool connected;
        if (checkIfMqttUserIsEmpty()) {
            connected =
                mqttClient.connect(G.mqtt.clientId, availabilityTopic.c_str(),
                                   0,          // QoS
                                   true,       // retain
                                   "offline"); // Last Will Message
        } else {
            connected =
                mqttClient.connect(G.mqtt.clientId, G.mqtt.user,
                                   G.mqtt.password, availabilityTopic.c_str(),
                                   0,          // QoS
                                   true,       // retain
                                   "offline"); // Last Will Message
        }
        if (!connected) {
            logger.print("MQTT: Broker refused connection, state ");
            logger.println(mqttClient.state());
            mqttFailure = failureForState(mqttClient.state());
            return;
        }
        mqttFailure = "disconnected";
    }

    // Send online status immediately after connection
    mqttClient.publish(availabilityTopic.c_str(), "online", true);

    // Main control
    mqttClient.subscribe(topic("cmd").c_str());

    // Re-announce discovery and state when Home Assistant (re)starts.
    mqttClient.subscribe(HOMEASSISTANT_STATUS_TOPIC);

    // Additional Topics
    mqttClient.subscribe(topic("scrolltext/set").c_str());
    mqttClient.subscribe(topic("effect_speed/set").c_str());
    mqttClient.subscribe(topic("auto_brightness/set").c_str());
    mqttClient.subscribe(topic("symbol/set").c_str());

    // Transition settings
    mqttClient.subscribe(topic("transition_type/set").c_str());
    mqttClient.subscribe(topic("transition_colorize/set").c_str());
    mqttClient.subscribe(topic("transition_duration/set").c_str());

    logger.println("MQTT Connected");
    sendDiscovery(); // Re-announce entities so they self-heal after a
                     // broker restart or purge of retained config
    sendState();     // Send initial state
    sendCapabilities();
}

//------------------------------------------------------------------------------

/* Description:

This function attempts to reconnect the MQTT client to the broker after a loss
of connection. It includes a retry mechanism with a maximum number of retries
and a timeout duration.

Input:

None
Output:

None
*/

void Mqtt::reInit() {
    static uint8_t retryCount = 0;
    static uint32_t lastRetryTime = 0;
    static uint32_t retryIntervall = RETRY_INTERVALL_WITHIN_5_MINUTES;

    if (millis() - lastRetryTime >= retryIntervall) {
        retryCount++;
        logger.print("Reconnecting to MQTT Server. Try ");
        logger.println(retryCount);
        lastRetryTime = millis();

        init();

        if (retryCount >= MAX_RETRIES_WITHIN_5_MINUTES) {
            logger.println("Switched to hourly MQTT connect retry");
            retryIntervall = RETRY_INTERVALL;
            retryCount = 0;
        }

        if (isConnected()) {
            retryCount = 0;
            retryIntervall = RETRY_INTERVALL_WITHIN_5_MINUTES;
        }
    }
}

//------------------------------------------------------------------------------

/* Description:

This function checks whether the MQTT client is currently connected to the MQTT
broker. It returns a boolean value indicating the connection status.

Input:

None
Output:

Boolean value:
true if the MQTT client is connected to the broker.
false if the MQTT client is not connected to the broker.
 */

bool Mqtt::isConnected() { return mqttClient.connected(); }

const char *Mqtt::status() {
    if (!G.mqtt.state || G.mqtt.serverAdress[0] == '\0') {
        return "not-configured";
    }
    if (isConnected()) {
        return "connected";
    }
    return mqttFailure;
}

void Mqtt::notifyStatus() {
    static const char *lastStatus = nullptr;
    const char *current = status();
    if (current == lastStatus) {
        return;
    }
    lastStatus = current;
    broadcastToWeb("mqtt-status", "status", current);
}

//------------------------------------------------------------------------------

/* Description:

This function is responsible for managing the MQTT client's main loop. It checks
the MQTT connection status and reinitializes the connection if necessary.
Additionally, it invokes the loop() function of the underlying MQTT client
library to handle incoming MQTT messages and maintain the connection.

Input:

None
Output:

None
*/

void Mqtt::loop() {
    static uint32_t lastStateUpdate = 0;
    const uint32_t STATE_UPDATE_INTERVAL = 30000; // Alle 30 Sekunden

    if (!isConnected()) {
        reInit();
    }
    mqttClient.loop();

    if (discoveryMigrationPending && isConnected() &&
        millis() - discoveryMigrationStartedAt >=
            DISCOVERY_MIGRATION_DELAY_MS) {
        discoveryMigrationPending = false;
        publishDiscoveryConfigs();
        clearRetiredDiscovery();
        discoveryMigrated = true;
    }

    // Regular status update
    if (millis() - lastStateUpdate >= STATE_UPDATE_INTERVAL) {
        sendState();
        lastStateUpdate = millis();
    }

    notifyStatus();
}

//------------------------------------------------------------------------------

/* Description:

This function handles incoming MQTT messages received from the broker. It
parses the payload as JSON data and updates the device's state and
parameters accordingly.

Input:

char *topic: A pointer to a character array containing the topic of the
received message. byte *payload: A pointer to an array of bytes containing
the payload of the received message. unsigned int length: The length of the
payload in bytes. Output:

None
*/

// Apply a label-based select command to a uint8_t setting, persist it, force a
// transition re-init, and always echo the resulting state label back. Unknown
// labels leave the setting unchanged but still echo the current state.
static void applyTransitionSelect(const char *id, const char *msg,
                                  const LabeledValue *table, size_t count,
                                  uint8_t &field) {
    uint8_t value;
    if (valueForLabel(table, count, msg, value)) {
        field = value;
        G.progInit = true;
        eeprom::write();
        sendMQTTUpdate();
    } else {
        logger.print("MQTT: Unknown option for ");
        logger.print(id);
        logger.print(": ");
        logger.println(msg);
    }
    mqttClient.publish((topic(id) + "/state").c_str(),
                       labelForValue(table, count, field, table[0].label),
                       true);
}

static void applySymbolSelect(const char *msg) {
    bool selected = customSymbols.select(msg);
    uint8_t symbol;
    if (!selected &&
        valueForLabel(SYMBOLS, LABELED_VALUE_COUNT(SYMBOLS), msg, symbol)) {
        G.bitmapSymbol = static_cast<BitmapSymbol>(symbol);
        selected = customSymbols.select(CustomSymbols::builtinName(
            static_cast<BitmapSymbol>(symbol)));
    }
    if (selected) {
        G.prog = COMMAND_MODE_SYMBOL;
        G.progInit = true;
        parametersChanged = true;
        sendMQTTUpdate();
    } else {
        logger.print("MQTT: Unknown symbol: ");
        logger.println(msg);
    }
}

void Mqtt::callback(char *receivedTopic, byte *payload, unsigned int length) {
    // Determine message type before parsing; not every topic uses JSON.
    String topicStr = String(receivedTopic);

    // Keep hostile or malformed MQTT payloads bounded. JSON is parsed directly
    // from PubSubClient's buffer so a bitmap does not also consume the stack.
    if (length >= MQTT_MAX_PAYLOAD_LENGTH) {
        logger.print("MQTT: Ignoring oversized payload on topic ");
        logger.println(topicStr);
        return;
    }

    // Home Assistant's birth message: re-announce discovery and state so the
    // device repopulates after an HA restart, even if retained config was lost.
    if (topicStr == HOMEASSISTANT_STATUS_TOPIC) {
        if (length == strlen("online") && !memcmp(payload, "online", length) &&
            mqttInstance) {
            logger.println("MQTT: Home Assistant online, re-announcing");
            mqttInstance->sendDiscovery();
            mqttInstance->sendState();
            mqttInstance->sendCapabilities();
        }
        return;
    }

    // MQTT switch commands are plain ON/OFF payloads, not JSON.
    if (topicStr == topic("auto_brightness/set")) {
        if (length >= MQTT_PLAIN_PAYLOAD_LENGTH)
            return;
        char msg[MQTT_PLAIN_PAYLOAD_LENGTH] = {0};
        memcpy(msg, payload, length);
        bool autoBrightnessChanged = false;
        if (strcmp(msg, "ON") == 0) {
            G.autoBrightEnabled = 1;
            logger.println("MQTT: Auto Brightness ON");
            autoBrightnessChanged = true;
        } else if (strcmp(msg, "OFF") == 0) {
            G.autoBrightEnabled = 0;
            logger.println("MQTT: Auto Brightness OFF");
            autoBrightnessChanged = true;
        } else {
            logger.print("MQTT: Unknown command: ");
            logger.println(msg);
        }

        if (autoBrightnessChanged) {
            parametersChanged = true;
        }

        // Always echo the current retained state, even for invalid commands.
        mqttClient.publish(topic("auto_brightness/state").c_str(),
                           G.autoBrightEnabled ? "ON" : "OFF", true);

        broadcastToWeb("autobright", "value", G.autoBrightEnabled);
        return;
    }

    // Transition selects/number/switch are plain payloads, not JSON. Each
    // applies the setting, persists it, re-inits so it takes effect, and echoes
    // the resulting state back to Home Assistant.
    char plainPayload[MQTT_PLAIN_PAYLOAD_LENGTH] = {0};
    const bool isPlainTransition =
        topicStr == topic("transition_type/set") ||
        topicStr == topic("transition_colorize/set") ||
        topicStr == topic("transition_duration/set") ||
        topicStr == topic("symbol/set");
    if (isPlainTransition) {
        if (length >= sizeof(plainPayload))
            return;
        memcpy(plainPayload, payload, length);
    }
    if (topicStr == topic("transition_type/set")) {
        applyTransitionSelect("transition_type", plainPayload, TRANSITION_TYPES,
                              LABELED_VALUE_COUNT(TRANSITION_TYPES),
                              G.transitionType);
        return;
    }
    if (topicStr == topic("transition_colorize/set")) {
        applyTransitionSelect("transition_colorize", plainPayload,
                              TRANSITION_COLORIZE,
                              LABELED_VALUE_COUNT(TRANSITION_COLORIZE),
                              G.colorize);
        return;
    }
    if (topicStr == topic("transition_duration/set")) {
        applyTransitionSelect("transition_duration", plainPayload,
                              TRANSITION_DURATION,
                              LABELED_VALUE_COUNT(TRANSITION_DURATION),
                              G.transitionDuration);
        return;
    }
    if (topicStr == topic("symbol/set")) {
        applySymbolSelect(plainPayload);
        return;
    }
    // Remaining command topics use JSON payloads.
    DynamicJsonDocument doc(MQTT_JSON_CAPACITY);
    DeserializationError error = deserializeJson(
        doc, static_cast<const byte *>(payload), length);
    if (error) {
        logger.print(F("deserializeJson() failed: "));
        logger.println(error.c_str());
        return;
    }

    // Process remaining messages
    if (topicStr == topic("cmd")) {
        // Home Assistant can send state, effect, color and brightness in one
        // JSON object. OFF must be terminal; otherwise a sibling brightness
        // field immediately turns the clock back on.
        if (doc["state"].is<const char *>() &&
            !strcmp(doc["state"].as<const char *>(), "OFF")) {
            const bool stateChanged = processState(doc);
            if (stateChanged && mqttInstance) {
                mqttInstance->sendState();
            }
            return;
        }

        processState(doc);
        if (!processSymbol(doc))
            return;
        processEffect(doc);
        processScrollingText(doc);
        processColor(doc);
        processBrightness(doc);
        processSpeed(doc);
    } else if (topicStr == topic("scrolltext/set")) {
        processScrollingText(doc);
    } else if (topicStr == topic("effect_speed/set")) {
        // Process direct string value
        if (length >= MQTT_PLAIN_PAYLOAD_LENGTH)
            return;
        char msg[MQTT_PLAIN_PAYLOAD_LENGTH] = {0};
        memcpy(msg, payload, length);
        int speed = atoi(msg);
        if (speed >= EFFECT_SPEED_MIN && speed <= EFFECT_SPEED_MAX) {
            G.effectSpeed = speed;

            // Effect speed is a user setting, so persist accepted values.
            eeprom::write();
            parametersChanged = true;

            // If we are in scrolltext mode, reinitialize the program
            if (G.prog == COMMAND_MODE_SCROLLINGTEXT) {
                G.progInit = true;
            }

            // Send new state to Home Assistant
            mqttClient.publish(topic("effect_speed/state").c_str(),
                               String(G.effectSpeed).c_str(), true);

            sendMQTTUpdate();
        }
    }
}

//------------------------------------------------------------------------------

/* Description:

This function is responsible for publishing the current state of the device
to an MQTT topic. It constructs a JSON message containing information about
the device state, such as the power state (ON or OFF), color settings, and
brightness. The constructed JSON message is then published to the MQTT
broker on a specified topic.

Input:

None
Output:

None
*/

void Mqtt::sendState() {
    // Main status
    {
        StaticJsonDocument<256> doc;
        doc["state"] = (led.getState()) ? "ON" : "OFF";

        // Calculate actual brightness value
        const bool usesEffectBrightness =
            G.prog == COMMAND_MODE_SCROLLINGTEXT ||
            G.prog == COMMAND_MODE_RAINBOWCYCLE ||
            G.prog == COMMAND_MODE_RAINBOW ||
            G.prog == COMMAND_MODE_SYMBOL;
        const float configuredBrightness =
            usesEffectBrightness ? G.effectBri / 100.0f
                                 : G.color[Foreground].B;
        float actualBrightness;
        if (G.autoBrightEnabled) {
            actualBrightness = (ledGain / 100.0f) * configuredBrightness;
        } else {
            actualBrightness = configuredBrightness;
        }
        doc["brightness"] = round(actualBrightness * 255);
        doc["color_mode"] = "hs";

        // Color as object with h and s
        JsonObject color = doc.createNestedObject("color");
        color["h"] = round(G.color[Foreground].H * 360); // Hue 0-360
        color["s"] = round(G.color[Foreground].S * 100); // Saturation 0-100

        const char *effect = modeName(G.prog);
        if (effect) {
            doc["effect"] = effect;
        }
        if (G.prog == COMMAND_MODE_SYMBOL)
            doc["symbol"] = customSymbols.activeName();

        char buffer[256];
        serializeJson(doc, buffer);
        mqttClient.publish(topic("status").c_str(), buffer, true);
    }

    // Send diagnostic values
    {
        StaticJsonDocument<320> doc;
        doc["lux"] = round(clockWork.getLuxValue()); // Round lux value
        doc["led_gain"] = round(ledGain); // Convert to percent and round
        doc["auto_brightness_source"] =
            autoBrightUsingBH1750 ? "BH1750" : "LDR";
        doc["rssi"] = WiFi.RSSI();             // WiFi signal strength
        doc["ip"] = WiFi.localIP().toString(); // Current IP address
        doc["uptime"] = millis() / 1000;       // Seconds since boot
        doc["reset_reason"] = resetReason();
        char buffer[320];
        serializeJson(doc, buffer);
        mqttClient.publish(topic("diagnostics").c_str(), buffer, true);
    }

    // Effect speed status - Always update current value
    {
        mqttClient.publish(topic("effect_speed/state").c_str(),
                           String(G.effectSpeed).c_str(), true);
    }

    // Scrolling text status
    {
        StaticJsonDocument<200> doc;
        doc["scrolling_text"] = G.scrollingText;
        char buffer[200];
        serializeJson(doc, buffer);
        mqttClient.publish(topic("scrolltext/state").c_str(), buffer, true);
    }

    // Auto brightness status
    {
        mqttClient.publish(topic("auto_brightness/state").c_str(),
                           G.autoBrightEnabled ? "ON" : "OFF", true);
    }

    {
        mqttClient.publish(topic("symbol/state").c_str(),
                           labelForValue(SYMBOLS, LABELED_VALUE_COUNT(SYMBOLS),
                                         G.bitmapSymbol, SYMBOLS[0].label),
                           true);
    }

    // Transition settings status (selects echo their labels)
    {
        mqttClient.publish(topic("transition_type/state").c_str(),
                           labelForValue(TRANSITION_TYPES,
                                         LABELED_VALUE_COUNT(TRANSITION_TYPES),
                                         G.transitionType,
                                         TRANSITION_TYPES[0].label),
                           true);
        mqttClient.publish(
            topic("transition_colorize/state").c_str(),
            labelForValue(TRANSITION_COLORIZE,
                          LABELED_VALUE_COUNT(TRANSITION_COLORIZE), G.colorize,
                          TRANSITION_COLORIZE[0].label),
            true);
        mqttClient.publish(
            topic("transition_duration/state").c_str(),
            labelForValue(TRANSITION_DURATION,
                          LABELED_VALUE_COUNT(TRANSITION_DURATION),
                          G.transitionDuration, TRANSITION_DURATION[1].label),
            true);
    }

    // Update online status
    mqttClient.publish(topic("availability").c_str(), "online", true);
}

void Mqtt::sendCapabilities() {
    const String base = topic("capabilities");
    StaticJsonDocument<768> root;
    root["command_topic"] = topic("cmd");
    JsonArray effects = root.createNestedArray("effects");
    const char *const effectNames[] = {
        "Wordclock", "Seconds",       "Digitalclock", "Color",
        "Rainbow",   "Rainbowcycle", "Scrollingtext", "Symbol"};
    for (const char *effect : effectNames)
        effects.add(effect);
    root["brightness"] = "0..255";
    root["color_h"] = "0..360";
    root["color_s"] = "0..100";
    root["speed"] = "1..10";
    JsonObject offExample = root.createNestedObject("off_example");
    offExample["state"] = "OFF";
    root["off_semantics"] = "all sibling fields are ignored";
    publishCapabilityJson(base + "/state", root);

    auto publishExample = [&base](const char *effect, uint16_t hue,
                                  uint8_t saturation, bool includeSpeed) {
        StaticJsonDocument<384> doc;
        JsonObject example = doc.createNestedObject("example");
        example["state"] = "ON";
        example["effect"] = effect;
        example["brightness"] = 128;
        if (includeSpeed)
            example["speed"] = 5;
        JsonObject color = example.createNestedObject("color");
        color["h"] = hue;
        color["s"] = saturation;
        publishCapabilityJson(base + "/effects/" + effect + "/state", doc);
    };
    publishExample("Wordclock", 235, 80, false);
    publishExample("Seconds", 0, 100, false);
    publishExample("Digitalclock", 120, 100, false);
    publishExample("Color", 240, 100, false);
    publishExample("Rainbow", 0, 100, true);
    publishExample("Rainbowcycle", 0, 100, true);

    StaticJsonDocument<512> scrolling;
    scrolling["scrolling_text"] = "required string";
    JsonObject scrollingExample = scrolling.createNestedObject("example");
    scrollingExample["state"] = "ON";
    scrollingExample["effect"] = "Scrollingtext";
    scrollingExample["scrolling_text"] = "Hello World!";
    scrollingExample["brightness"] = 128;
    scrollingExample["speed"] = 5;
    JsonObject scrollingColor = scrollingExample.createNestedObject("color");
    scrollingColor["h"] = 120;
    scrollingColor["s"] = 100;
    publishCapabilityJson(base + "/effects/Scrollingtext/state", scrolling);

    sendSymbolCapabilities();
}

void Mqtt::sendSymbolCapabilities() {
    const String capabilityTopic =
        topic("capabilities") + "/effects/Symbol/state";
    DynamicJsonDocument doc(2048);
    doc["symbol"] = "required string";
    doc["leds"] =
        "omit=select, non-empty=create/update, empty=delete custom/reset built-in";
    JsonArray builtins = doc.createNestedArray("builtin_symbols");
    for (uint8_t i = 0; i < BitmapSymbol::MAX_BITMAP_SYMBOLS; ++i)
        builtins.add(CustomSymbols::builtinName(static_cast<BitmapSymbol>(i)));
    JsonArray custom = doc.createNestedArray("custom_symbols");
    for (uint8_t i = 0; i < customSymbols.customCount(); ++i)
        custom.add(customSymbols.customName(i));

    JsonObject example = doc.createNestedObject("example");
    example["state"] = "ON";
    example["effect"] = "Symbol";
    example["symbol"] = "Heart";
    example["brightness"] = 128;

    JsonObject create = doc.createNestedObject("create_or_update_example");
    create["state"] = "ON";
    create["effect"] = "Symbol";
    create["symbol"] = "MySymbol";
    JsonArray leds = create.createNestedArray("leds");
    const uint8_t ledExamples[] = {1, 2, 3, 10, 11, 12};
    for (uint8_t ledIndex : ledExamples)
        leds.add(ledIndex);

    JsonObject remove = doc.createNestedObject("delete_example");
    remove["state"] = "ON";
    remove["effect"] = "Symbol";
    remove["symbol"] = "MySymbol";
    remove.createNestedArray("leds");
    publishCapabilityJson(capabilityTopic, doc);
}

//------------------------------------------------------------------------------

/* Description:

This function publishes MQTT discovery messages for Home Assistant,
providing configuration details for a light entity. It constructs a JSON
payload according to Home Assistant's MQTT discovery format and
publishes it to the appropriate topic.

Input:

None
Output:

None
*/

void Mqtt::sendDiscovery() {
    if (discoveryMigrated) {
        publishDiscoveryConfigs();
        return;
    }
    mqttClient.publish(discoveryTopic("device", macDiscoveryNode()).c_str(),
                       "{\"migrate_discovery\":true}");
    discoveryMigrationPending = true;
    discoveryMigrationStartedAt = millis();
}

void Mqtt::publishDiscoveryConfigs() {
    // The MAC is the stable device identifier and the base for every entity's
    // unique_id, so renaming the MQTT base topic never orphans the device. The
    // colon-free variant is used in the discovery topic path.
    String unique_id = WiFi.macAddress();
    String discoveryNode = macDiscoveryNode();

    String base = String(G.mqtt.topic);
    DynamicJsonDocument doc(3072);

    // Light: the device's primary entity. name=null makes it inherit the device
    // name instead of repeating it (Home Assistant has_entity_name convention).
    beginDiscovery(doc, unique_id);
    doc["uniq_id"] = unique_id;
    doc["name"] = (const char *)nullptr;
    doc["schema"] = "json";
    doc["stat_t"] = base + "/status";
    doc["cmd_t"] = base + "/cmd";
    doc["brightness"] = true;
    doc["bri_scl"] = 255;
    doc.createNestedArray("sup_clrm").add("hs");
    doc["optimistic"] = false;
    doc["effect"] = true;
    JsonArray effectList = doc.createNestedArray("fx_list");
    for (const ModeEntry &mode : modeTable()) {
        effectList.add(mode.name);
    }
    publishJsonStream(discoveryTopic("light", discoveryNode), doc);

    // Text entity for the scrolling text mode.
    beginDiscovery(doc, unique_id);
    doc["uniq_id"] = unique_id + "_scrolltext";
    doc["name"] = "Scrolling Text";
    doc["ic"] = "mdi:text";
    doc["stat_t"] = base + "/scrolltext/state";
    doc["cmd_t"] = base + "/scrolltext/set";
    doc["val_tpl"] = "{{ value_json.scrolling_text }}";
    doc["cmd_tpl"] = "{ \"scrolling_text\": {{ value | to_json }} }";
    doc["max"] = sizeof(G.scrollingText) - 1;
    publishJsonStream(discoveryTopic("text", discoveryNode + "_scrolltext"),
                      doc);

    // Notify entity: pushes a message to the marquee. It targets the JSON
    // command topic with both the text and the Scrollingtext effect, so the
    // clock switches to scrolling-text mode and shows the message immediately.
    beginDiscovery(doc, unique_id);
    doc["uniq_id"] = unique_id + "_message";
    doc["name"] = "Message";
    doc["ic"] = "mdi:message-text";
    doc["cmd_t"] = base + "/cmd";
    doc["cmd_tpl"] = "{\"scrolling_text\": {{ value | to_json }}, \"effect\": "
                     "\"Scrollingtext\"}";
    publishJsonStream(discoveryTopic("notify", discoveryNode + "_message"),
                      doc);

    // Number entity for animation/effect speed.
    beginDiscovery(doc, unique_id);
    doc["uniq_id"] = unique_id + "_effect_speed";
    doc["name"] = "Effect Speed";
    doc["ic"] = "mdi:speedometer";
    doc["stat_t"] = base + "/effect_speed/state";
    doc["cmd_t"] = base + "/effect_speed/set";
    doc["min"] = 1;
    doc["max"] = 10;
    doc["step"] = 1;
    publishJsonStream(discoveryTopic("number", discoveryNode + "_effect_speed"),
                      doc);

    // Switch entity for ambient-light based brightness control.
    beginDiscovery(doc, unique_id);
    doc["uniq_id"] = unique_id + "_auto_brightness";
    doc["name"] = "Auto Brightness";
    doc["ic"] = "mdi:brightness-auto";
    doc["dev_cla"] = "switch";
    doc["stat_t"] = base + "/auto_brightness/state";
    doc["cmd_t"] = base + "/auto_brightness/set";
    doc["pl_on"] = "ON";
    doc["pl_off"] = "OFF";
    publishJsonStream(
        discoveryTopic("switch", discoveryNode + "_auto_brightness"), doc);

    publishSelect(doc, unique_id, discoveryNode, "symbol", "Symbol",
                  "mdi:emoticon-outline", SYMBOLS,
                  LABELED_VALUE_COUNT(SYMBOLS));

    // Transition settings.
    publishSelect(doc, unique_id, discoveryNode, "transition_type",
                  "Transition Type", "mdi:transition", TRANSITION_TYPES,
                  LABELED_VALUE_COUNT(TRANSITION_TYPES));
    publishSelect(doc, unique_id, discoveryNode, "transition_colorize",
                  "Transition Colorize", "mdi:palette", TRANSITION_COLORIZE,
                  LABELED_VALUE_COUNT(TRANSITION_COLORIZE));
    publishSelect(doc, unique_id, discoveryNode, "transition_duration",
                  "Transition Duration", "mdi:timer-outline",
                  TRANSITION_DURATION,
                  LABELED_VALUE_COUNT(TRANSITION_DURATION));

    // Diagnostic sensors, all read from the shared diagnostics topic.
    publishDiagSensor(doc, unique_id, discoveryNode, "lux", "Illuminance",
                      "illuminance", "lx", "mdi:white-balance-sunny",
                      "measurement", "{{ value_json.lux }}");
    publishDiagSensor(doc, unique_id, discoveryNode, "led_gain", "LED Gain",
                      "power_factor", "%", "mdi:brightness-percent",
                      "measurement", "{{ value_json.led_gain }}");
    publishDiagSensor(doc, unique_id, discoveryNode, "auto_brightness_source",
                      "Auto Brightness Source", nullptr, nullptr,
                      "mdi:lightbulb-auto", nullptr,
                      "{{ value_json.auto_brightness_source }}");
    publishDiagSensor(doc, unique_id, discoveryNode, "rssi", "WiFi Signal",
                      "signal_strength", "dBm", nullptr, "measurement",
                      "{{ value_json.rssi }}");
    publishDiagSensor(doc, unique_id, discoveryNode, "ip", "IP Address",
                      nullptr, nullptr, "mdi:ip-network", nullptr,
                      "{{ value_json.ip }}");
    publishDiagSensor(doc, unique_id, discoveryNode, "uptime", "Uptime",
                      "duration", "s", nullptr, "total_increasing",
                      "{{ value_json.uptime }}");

    // Make the device available now that its entities are announced.
    mqttClient.publish(topic("availability").c_str(), "online", true);
}
