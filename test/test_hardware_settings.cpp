/*
 * The hardware settings record is stored next to the legacy config and must
 * only be trusted when signature, ranges and checksum all agree.
 */

#include "HardwareSettings.h"

#include "support/check.h"

using namespace hardwareSettings;

int main() {
    const Settings defaults = factoryDefaults();
    check(defaults.storedValid(), "factory defaults are stored valid");
    check(!Settings().storedValid(), "unsealed record is not stored valid");

    Settings corrupt = defaults;
    corrupt.supplyMa ^= 1;
    check(!corrupt.storedValid(), "checksum detects a changed field");

    Settings badSignature = defaults;
    badSignature.signature = 0;
    check(!badSignature.sealed().storedValid(), "wrong signature rejected");

    Settings badFlags = defaults;
    badFlags.flags = 0x80;
    check(!badFlags.sealed().storedValid(), "unknown flag rejected");

    Settings badOffset = defaults;
    badOffset.ringOffset = badOffset.ringCount;
    check(!badOffset.sealed().storedValid(), "ring offset beyond count");

    Settings badReserve = defaults;
    badReserve.reserveMa = badReserve.supplyMa + 1;
    check(!badReserve.sealed().storedValid(), "reserve above supply rejected");

    Settings erased;
    uint8_t *raw = reinterpret_cast<uint8_t *>(&erased);
    for (unsigned i = 0; i < sizeof(erased); i++)
        raw[i] = 0xFF;
    check(!erased.storedValid(), "erased EEPROM is not stored valid");

    check(migrate(5, 0).sealed().storedValid(), "migrated record is valid");
    check(!migrate(5, 0).has(RingEnabled), "no legacy frame keeps ring off");

    const Settings legacy = migrate(5, 60);
    check(legacy.sealed().storedValid(), "migrated frame record is valid");
    check(legacy.has(RingEnabled) && legacy.ringCount == 60 &&
              legacy.ringOffset == 7,
          "legacy 60 LED frame keeps count and its count/8 offset");
    check(migrate(5, 200).sealed().storedValid(), "largest legacy frame");
    check(migrate(5, 1).sealed().storedValid(), "smallest legacy frame");
    check(!migrate(5, 201).has(RingEnabled), "implausible legacy frame ignored");
    check(!migrate(5, 255).has(RingEnabled), "erased legacy frame ignored");
    check(!factoryDefaults().has(RingEnabled), "ring is off by default");
    check(StorageAddress + sizeof(Settings) <= 511,
          "record fits below the power cycle counter");
    return report("test_hardware_settings");
}
