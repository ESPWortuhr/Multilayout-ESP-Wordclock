#include "TelnetLog.h"
#include "Config.h"

#ifdef ESP8266
#include <ESP8266WiFi.h>
#elif defined(ESP32)
#include <WiFi.h>
#include <lwip/sockets.h>
#endif

TelnetLog logger;

namespace {

constexpr uint16_t TELNET_PORT = 23;
constexpr size_t CHUNK_SIZE = 256;
constexpr size_t LOCKED_BYTES = 64;
#ifdef ESP8266
constexpr uint32_t HISTORY_SIZE = 2048;
#else
constexpr uint32_t HISTORY_SIZE = 8192;
#endif
static_assert((HISTORY_SIZE & (HISTORY_SIZE - 1)) == 0,
              "HISTORY_SIZE must be a power of two");

WiFiServer server(TELNET_PORT);
WiFiClient client;
bool serverStarted = false;

uint8_t history[HISTORY_SIZE];
uint32_t written = 0;
uint32_t stored = 0;
uint32_t sent = 0;

#ifdef ESP32
portMUX_TYPE historyMux = portMUX_INITIALIZER_UNLOCKED;
#endif

//------------------------------------------------------------------------------

class HistoryLock {
public:
#ifdef ESP32
    HistoryLock() { portENTER_CRITICAL(&historyMux); }
    ~HistoryLock() { portEXIT_CRITICAL(&historyMux); }
#else
    HistoryLock() {}
#endif
    HistoryLock(const HistoryLock &) = delete;
    HistoryLock &operator=(const HistoryLock &) = delete;
};

//------------------------------------------------------------------------------

void rememberChunk(const uint8_t *buffer, size_t size) {
    HistoryLock lock;
    for (size_t i = 0; i < size; i++) {
        history[written % HISTORY_SIZE] = buffer[i];
        written++;
    }
    stored = min<uint32_t>(HISTORY_SIZE, stored + size);
}

//------------------------------------------------------------------------------

void remember(const uint8_t *buffer, size_t size) {
    while (size > 0) {
        const size_t length = min(size, LOCKED_BYTES);
        rememberChunk(buffer, length);
        buffer += length;
        size -= length;
    }
}

//------------------------------------------------------------------------------

void rewindToOldest() {
    HistoryLock lock;
    sent = written - stored;
}

//------------------------------------------------------------------------------

size_t copyPending(uint8_t *chunk) {
    size_t length = 0;
    while (length < CHUNK_SIZE) {
        HistoryLock lock;
        if (written - sent > stored) {
            if (length > 0) {
                break;
            }
            sent = written - stored;
        }
        const size_t part = min<uint32_t>(
            min(LOCKED_BYTES, CHUNK_SIZE - length), written - sent - length);
        if (part == 0) {
            break;
        }
        for (size_t i = 0; i < part; i++) {
            chunk[length + i] = history[(sent + length + i) % HISTORY_SIZE];
        }
        length += part;
    }
    return length;
}

//------------------------------------------------------------------------------

int sendWithoutBlocking(const uint8_t *chunk, size_t length) {
#ifdef ESP8266
    const size_t space = client.availableForWrite();
    return space == 0 ? 0 : client.write(chunk, min(space, length));
#else
    const int result = send(client.fd(), chunk, length, MSG_DONTWAIT);
    if (result < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        return 0;
    }
    return result;
#endif
}

//------------------------------------------------------------------------------

void sendPending() {
    uint8_t chunk[CHUNK_SIZE];
    for (uint32_t total = 0; total < HISTORY_SIZE;) {
        const size_t length = copyPending(chunk);
        if (length == 0) {
            return;
        }
        const int result = sendWithoutBlocking(chunk, length);
        if (result < 0) {
            client.stop();
            return;
        }
        sent += result;
        total += result;
        if (static_cast<size_t>(result) < length) {
            return;
        }
    }
}

} // namespace

//------------------------------------------------------------------------------

void TelnetLog::setEnabled(bool enabled) {
#if !WEB_PROTECTED
    if (enabled == serverStarted) {
        return;
    }
    if (enabled) {
        server.begin();
        server.setNoDelay(true);
    } else {
        client.stop();
        server.stop();
    }
    serverStarted = enabled;
#endif
}

//------------------------------------------------------------------------------

void TelnetLog::loop() {
    if (!serverStarted) {
        return;
    }

#ifdef ESP8266
    WiFiClient incoming = server.accept();
#else
    WiFiClient incoming = server.available();
#endif
    if (incoming) {
        client.stop();
        client = incoming;
        client.setNoDelay(true);
#ifdef ESP8266
        client.setTimeout(200);
#endif
        rewindToOldest();
    }

    if (!client.connected()) {
        client.stop();
        return;
    }
    for (size_t i = 0; i < CHUNK_SIZE && client.available(); i++) {
        client.read();
    }
    sendPending();
}

//------------------------------------------------------------------------------

size_t TelnetLog::write(uint8_t c) { return write(&c, 1); }

//------------------------------------------------------------------------------

size_t TelnetLog::write(const uint8_t *buffer, size_t size) {
    Serial.write(buffer, size);
    remember(buffer, size);
    return size;
}
