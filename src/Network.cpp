#include "Network.h"

#include "Config.h" // WIFI_VERBOSE, MANUAL_WIFI_SETTINGS, CP_* ...
#include "TelnetLog.h"
#include <WiFiManager.h>

#if defined(ESP8266)
#include <ESP8266mDNS.h>
#elif defined(ESP32)
#include <ESPmDNS.h>
#include <esp_netif.h>
#endif

namespace {
// The WiFiManager instance is an implementation detail of Network and is not
// used outside this translation unit.
WiFiManager wifiManager(Serial);

Network::TimeHandler portalSetTime;
Network::SettingsRenderer portalRenderSettings;
Network::SettingsApplier portalApplySettings;

std::vector<const char *> portalMenu = {"wifi", "custom", "info",
                                        "exit", "sep",    "update"};

const char PORTAL_TIME_SCRIPT[] =
    "<script>(function(){var x=new XMLHttpRequest();"
    "x.open('GET','/clocktime?t='+Math.floor(Date.now()/1000));"
    "x.send();})();</script>";

// WiFiManager restarts the portal timeout for its own pages only, so the clock
// page requests one of them in the background.
const char PORTAL_KEEP_OPEN_SCRIPT[] =
    "<script>(function(){var x=new XMLHttpRequest();"
    "x.open('GET','/status');x.send();})();</script>";

const char PORTAL_MENU_HTML[] =
    "<form action='/clock' method='get'><button>Clock</button></form><br/>";

constexpr time_t MIN_VALID_TIME = 1700000000;

constexpr uint16_t PORTAL_TIMEOUT_SECONDS = 120;
constexpr uint16_t PORTAL_IN_USE_TIMEOUT_SECONDS = 300;
constexpr uint32_t RECONNECT_INTERVAL_MS = 60000;

bool hasExternalRtc = false;
bool portalHasTimeout = false;
bool portalExitRequested = false;
bool stationDisabled = false;

void applyPortalTime(time_t utc) {
    if (utc < MIN_VALID_TIME || !portalSetTime) {
        return;
    }
    logger.println("Time set from captive portal");
    portalSetTime(utc);
}

bool parseLocalTime(const String &value, time_t &utc) {
    int hour = 0;
    int minute = 0;
    if (sscanf(value.c_str(), "%d:%d", &hour, &minute) != 2 || hour < 0 ||
        hour > 23 || minute < 0 || minute > 59) {
        return false;
    }
    time_t now = time(nullptr);
    struct tm tm;
    localtime_r(&now, &tm);
    if (now < MIN_VALID_TIME) {
        tm.tm_year = 2025 - 1900;
        tm.tm_mon = 0;
        tm.tm_mday = 1;
    }
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = 0;
    tm.tm_isdst = -1;
    utc = mktime(&tm);
    return true;
}

// Somebody is filling in the portal: give them more time than an unused one.
void extendPortalTimeout() {
    if (portalHasTimeout) {
        wifiManager.setConfigPortalTimeout(PORTAL_IN_USE_TIMEOUT_SECONDS);
    }
}

// Requested by PORTAL_TIME_SCRIPT on every page of the portal.
void handlePortalTime() {
    extendPortalTimeout();
    auto &server = *wifiManager.server;
    applyPortalTime(strtoul(server.arg("t").c_str(), nullptr, 10));
    server.send(204);
}

void handlePortalClock() {
    auto &server = *wifiManager.server;
    String status;

    if (server.hasArg("settings") && portalApplySettings) {
        portalApplySettings([&server](const char *name, String &value) {
            if (!server.hasArg(name)) {
                return false;
            }
            value = server.arg(name);
            return true;
        });
        status = "Settings saved";
    }

    time_t manualTime = 0;
    if (server.hasArg("time") &&
        parseLocalTime(server.arg("time"), manualTime)) {
        applyPortalTime(manualTime);
        status = "Time saved";
    }

    time_t now = time(nullptr);
    struct tm tm;
    localtime_r(&now, &tm);
    char timeValue[6];
    snprintf(timeValue, sizeof(timeValue), "%02d:%02d", tm.tm_hour, tm.tm_min);

    String page = FPSTR(HTTP_HEAD_START);
    page.replace(FPSTR(T_v), "Clock");
    page += FPSTR(HTTP_STYLE);
    page += PORTAL_TIME_SCRIPT;
    page += PORTAL_KEEP_OPEN_SCRIPT;
    String headEnd = FPSTR(HTTP_HEAD_END);
    headEnd.replace(FPSTR(T_c), "");
    page += headEnd;
    page += "<h3>Clock</h3>";
    if (status.length() > 0) {
        page += "<div class='msg S'>" + status + "</div>";
    }
    if (now >= MIN_VALID_TIME) {
        page += "<p>Current time: " + String(timeValue) + "</p>";
    }
    if (portalRenderSettings) {
        page += "<form action='/clock' method='post'>"
                "<input type='hidden' name='settings' value='1'>";
        page += portalRenderSettings();
        page += "<button type='submit'>Save settings</button></form><br/>";
    }
    page += "<form action='/clock' method='get'>"
            "<label for='time'>Time</label>"
            "<input type='time' id='time' name='time' required value='";
    page += timeValue;
    page += "'><button type='submit'>Save time</button></form><br/>"
            "<form action='/exit' method='get'>"
            "<button>Continue without WiFi</button></form>";
    page += FPSTR(HTTP_BACKBTN);
    page += FPSTR(HTTP_END);

    server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    server.send(200, "text/html", page);
}

// Replaces the handler of WiFiManager, which does not tell whether the portal
// was left by the user or by the timeout.
void handlePortalExit() {
    auto &server = *wifiManager.server;
    String page = FPSTR(HTTP_HEAD_START);
    page.replace(FPSTR(T_v), "Exit");
    page += FPSTR(HTTP_STYLE);
    String headEnd = FPSTR(HTTP_HEAD_END);
    headEnd.replace(FPSTR(T_c), "");
    page += headEnd;
    page += "Exiting";
    page += FPSTR(HTTP_END);

    server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    server.send(200, "text/html", page);
    delay(2000); // let the page reach the client before the AP goes down

    portalExitRequested = true;
    wifiManager.stopConfigPortal();
}

void registerPortalRoutes() {
    wifiManager.server->on("/clocktime", handlePortalTime);
    wifiManager.server->on("/clock", handlePortalClock);
    wifiManager.server->on("/exit", handlePortalExit);
}

void configurePortal() {
    wifiManager.setMenu(portalMenu);
    wifiManager.setCustomMenuHTML(PORTAL_MENU_HTML);
    wifiManager.setCustomHeadElement(PORTAL_TIME_SCRIPT);
    wifiManager.setWebServerCallback(registerPortalRoutes);
}

#if MANUAL_WIFI_SETTINGS
struct WifiCredentials {
    const char *ssid;
    const char *password;
};

const WifiCredentials MANUAL_NETWORKS[] = {
    {WIFI_SSID, WIFI_PASSWORD},
    {WIFI_SSID_2, WIFI_PASSWORD_2},
    {WIFI_SSID_3, WIFI_PASSWORD_3},
};

bool hasSavedNetwork() {
    for (const WifiCredentials &network : MANUAL_NETWORKS) {
        if (network.ssid[0] != '\0') {
            return true;
        }
    }
    return false;
}

bool connectSavedNetwork() {
    bool connected = false;
    wifiManager.setEnableConfigPortal(false);
    for (const WifiCredentials &network : MANUAL_NETWORKS) {
        if (network.ssid[0] == '\0') {
            continue;
        }
        wifiManager.preloadWiFi(network.ssid, network.password);
        if (wifiManager.autoConnect()) {
            connected = true;
            break;
        }
    }
    wifiManager.setEnableConfigPortal(true);
    return connected;
}

// Tries one network per call, without waiting for the result.
void beginReconnect() {
    constexpr size_t count =
        sizeof(MANUAL_NETWORKS) / sizeof(MANUAL_NETWORKS[0]);
    static size_t next = 0;
    for (size_t i = 0; i < count; i++) {
        const WifiCredentials &network = MANUAL_NETWORKS[next];
        next = (next + 1) % count;
        if (network.ssid[0] != '\0') {
            WiFi.begin(network.ssid, network.password);
            return;
        }
    }
}
#else
bool hasSavedNetwork() {
#if defined(ESP32)
    // The stored credentials can only be read once the driver is running.
    if (WiFi.getMode() == WIFI_MODE_NULL) {
        WiFi.mode(WIFI_STA);
    }
#endif
    return wifiManager.getWiFiIsSaved();
}

bool connectSavedNetwork() {
    wifiManager.setEnableConfigPortal(false);
    const bool connected = wifiManager.autoConnect();
    wifiManager.setEnableConfigPortal(true);
    return connected;
}

void beginReconnect() { WiFi.begin(); }
#endif

/*
 * After a power failure the clock is usually up before the router. The portal
 * switches the station off, so without a timeout the clock would sit in it
 * until somebody restarts it. Alternate between the saved network and the
 * portal instead.
 *
 * Restarting is not an option: every boot that does not get past setup() counts
 * as a power cycle, and six of them reset the clock to its defaults.
 */
void connectOrRunPortal(Network &network) {
    while (!connectSavedNetwork()) {
        portalExitRequested = false;
        network.startConfigPortal();

        if (WiFi.status() == WL_CONNECTED || portalExitRequested ||
            !hasSavedNetwork()) {
            return;
        }
        // The RTC provides the time: show it and let loop() reconnect.
        if (hasExternalRtc) {
            return;
        }
        logger.println("[WiFi] not connected, trying the saved network again");
    }
}

void reconnectIfLost() {
    static uint32_t lastAttempt = 0;

    if (WiFi.status() == WL_CONNECTED) {
        lastAttempt = millis();
        return;
    }
    if (stationDisabled || millis() - lastAttempt < RECONNECT_INTERVAL_MS) {
        return;
    }
    lastAttempt = millis();
    if (hasSavedNetwork()) {
        logger.println("[WiFi] not connected, reconnecting");
        beginReconnect();
    }
}
} // namespace

void Network::info() {
#if WIFI_VERBOSE
    WiFi.printDiag(Serial);
#endif
}

int Network::getQuality() {
    int rssi = WiFi.RSSI();
    return wifiManager.getRSSIasQuality(rssi);
}

void Network::rtcMode() { hasExternalRtc = true; }

void Network::disable() {
    stationDisabled = true;
    wifiManager.disconnect();
}

void Network::resetSettings() {
    wifiManager.resetSettings();
    wifiManager.reboot();
}

String Network::getSSID() { return wifiManager.getWiFiSSID(); }

void Network::changeHostname(const char *hostname) {
    wifiManager.setHostname(hostname);
#if defined(ESP8266)
    WiFi.hostname(hostname);
    MDNS.setHostname(hostname);
#elif defined(ESP32)
    WiFi.setHostname(hostname);
    esp_netif_set_hostname(esp_netif_get_handle_from_ifkey("WIFI_STA_DEF"),
                           hostname);
    mdns_hostname_set(hostname);
    WiFi.reconnect();
#endif
}

void Network::setPortalHandlers(TimeHandler setTime,
                                SettingsRenderer renderSettings,
                                SettingsApplier applySettings) {
    portalSetTime = setTime;
    portalRenderSettings = renderSettings;
    portalApplySettings = applySettings;
}

void Network::setup(const char *hostname) {
    wifiManager.setHostname(hostname);
    configurePortal();
    wifiManager.setConnectTimeout(20);
    connectOrRunPortal(*this);
    // explicitly disable AP, esp defaults to STA+AP
    WiFi.enableAP(false);

#if defined(ESP8266)
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
#elif defined(ESP32)
    WiFi.setSleep(false);
#endif
    WiFi.setAutoReconnect(true);

    Network::info();
}

void Network::startConfigPortal() {
    configurePortal();
    // Opening a page of the portal restarts and extends the timeout. Without a
    // saved network there is nothing to go back to, so the portal stays open.
    portalHasTimeout = hasExternalRtc || hasSavedNetwork();
    wifiManager.setConfigPortalTimeout(portalHasTimeout ? PORTAL_TIMEOUT_SECONDS
                                                        : 0);
#if CP_PROTECTED
    wifiManager.startConfigPortal(CP_SSID, CP_PASSWORD);
#else
    wifiManager.startConfigPortal(CP_SSID);
#endif
}

void Network::loop() {
    wifiManager.process();
    reconnectIfLost();
}
