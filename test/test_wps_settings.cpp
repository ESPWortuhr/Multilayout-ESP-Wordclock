/*
 * Records written before WPS existed carry no pin and WPS off. Migration may
 * give those the factory pin, but must never override an explicit choice.
 */

#include "HardwareSettings.h"

#include "support/check.h"

using namespace hardwareSettings;

int main() {
    Settings unconfigured;
    unconfigured.flags = 0;
    unconfigured.wpsPin = PinDisabled;
    check(applyWpsDefault(unconfigured, true, 19), "unconfigured WPS migrated");
    check(unconfigured.has(WpsEnabled) && unconfigured.wpsPin == 19,
          "migration enables WPS on the default pin");
    check(unconfigured.sealed().storedValid(), "migrated record stays valid");

    Settings off;
    off.flags = 0;
    off.wpsPin = 21;
    check(!applyWpsDefault(off, true, 19), "explicit pin with WPS off is kept");
    check(!off.has(WpsEnabled) && off.wpsPin == 21,
          "explicit choice untouched");

    Settings on;
    on.flags = WpsEnabled;
    on.wpsPin = 22;
    check(!applyWpsDefault(on, true, 19), "enabled WPS is kept");
    check(on.wpsPin == 22, "enabled pin untouched");

    Settings notSupported;
    notSupported.flags = 0;
    notSupported.wpsPin = PinDisabled;
    check(!applyWpsDefault(notSupported, false, 19),
          "targets without a default are left alone");
    check(!notSupported.has(WpsEnabled), "WPS stays off without a default");

    check(!Settings().has(WpsEnabled) && Settings().wpsPin == PinDisabled,
          "host build has no WPS default");
    return report("test_wps_settings");
}
