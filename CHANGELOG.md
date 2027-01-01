# Changelog

## V5.1.2

Version 5.1.2 adds front layouts for Danish, Norwegian, Greek, Czech and Japanese and corrects the words on five existing layouts.

### Upgrade notes

- Updating from 5.1.x keeps all settings (`SERNR` is still 510). Updating from 5.0.x or older resets all settings, see the notes for 5.1.0.
- No native speaker has checked the five new layouts yet. Please have the words checked before you make a front plate, and report corrections as an issue.

### Added

- Front layouts with 10 x 11 letters for Danish, Norwegian (#923), Greek, Czech (#924) and Japanese (#925), with front plates in 250, 300, 400 and 500 mm. The Japanese plates are only available as editable drawings, because the stencil font has no Japanese characters.
- `MANUAL_WIFI_SETTINGS` in `Config.h` accepts up to three WiFi networks. At startup the clock tries them in the given order, each for up to 20 seconds (#913).

### Fixed

- Bengali: the hour is no longer one too high from :30 to :34 and from :40 to :59 (#914).
- German (Mrrioes): a quarter to shows `VIERTEL VOR` instead of `ZWANZIGKVOR` (#914).
- French: the minutes before midnight name `MINUIT` instead of `MIDI` (#914), and the half hour after `HEURE` and `HEURES` shows `DEMIE` instead of `DEMI` (#922).
- Spanish: `ES LA` and `SON LAS` match the hour at 11:55 and 12:55 (#914).
- Italian: one o'clock reads `È L'UNA` without `SONO LE ORE` (#914).

### Internal / Maintenance

- Bumped version in `package.json` to `5.1.2`.

## V5.1.1

Version 5.1.1 lets MQTT and Home Assistant choose the symbol and keeps the clock dark in every mode while it is switched off.

### Upgrade notes

- Updating from 5.1.0 keeps all settings (`SERNR` is still 510). Updating from 5.0.x or older resets all settings, see the notes for 5.1.0.

### Added

- The symbol can be chosen over MQTT with `<TOPIC>/symbol/set` and with a "Symbol" select in Home Assistant. The names are `Heart`, `Smiley`, `Note`, `Snow`, `Mail`, `Bell`, `Stop` and `Standby` (#908, #909).

### Fixed

- Switching the clock off now also works in the symbol mode and in the effect modes. Before, the next frame lit the LEDs again while MQTT reported the clock as off. An effect or symbol selected while the clock is off appears after switching it on (#909).
- The bell symbol on 11x10 and larger layouts is no longer shifted in one row (#909).

### Internal / Maintenance

- Bumped version in `package.json` to `5.1.1`.

## V5.1.0

Version 5.1.0 adds 15 effect modes, a transition that shows every effect in turn, a log over Telnet and an installer that flashes the clock from the browser.

### Upgrade notes

- Updating from 5.0.x or older resets all settings to default values (`SERNR` changed from 500 to 510). Note your hardware pins, MQTT, OpenWeatherMap and layout settings before updating. The WiFi credentials are kept.

### Added

- 15 new effect modes: Plasma, Starfield, Aurora, Matrix, Firework, Snake, Candle, Radar, Spiral, Water drops, Ocean waves, Lava lamp, Thunderstorm, Knight Rider and ECG. Brightness and speed can be set for each of them, and they are also available through MQTT and the hardware button (#868).
- The modes on the functions page are grouped into categories (#868).
- Transition "In sequence", which shows every transition effect in turn. It is also available in Home Assistant and with the hardware button (#895).
- Web installer that flashes the ESP8266, ESP32, ESP32-C3 and ESP32-S3 (16 MB flash) from the browser: https://espwortuhr.github.io/Multilayout-ESP-Wordclock/install/ (#887).
- The log of the clock can be read over Telnet on port 23. It is off by default and can be enabled in the settings. Telnet has no login and no encryption, so anyone in the same network can read the log while it is enabled (#903).

### Changed

- The effect list in Home Assistant follows the order of the hardware button, so `Digitalclock` moved towards the end. The names of the existing effects are unchanged.

### Fixed

- The help texts of the brightness settings show their line breaks.

### Internal / Maintenance

- All effect modes share one interface, and the valid modes, their MQTT names and the hardware button order come from a single table.
- New host test that limits how far the brightness and hue of every effect mode may jump from frame to frame. The host tests now run on GitHub for every push and pull request.
- Removed the migrations for settings stored by older versions.
- Updated `domutils`, which only the HTML linter of the build pulls in, to a version without known vulnerabilities.
- Bumped version in `package.json` to `5.1.0`.

## V5.0.1

Added ESP32S3.

### Added

- Build target `ESP32S3` for ESP32-S3 boards (ESP32-S3-DevKitC-1, 16 MB flash, PSRAM). The default LED pin on this target is GPIO 4, because GPIO 3 is a strapping pin on the S3. The nightly build now includes the S3 firmware.

### Fixed

- The reference ambient light of the automatic brightness was sent with three digits but read with four by the firmware, so every value below 1000 lx fell back to 10 lx (#882).

### Internal / Maintenance

- Front panels and assembly templates for all layouts regenerated (#847, #848).
- Shortened the README and added the screenshots in light and dark mode (#844).
- Updated stylelint to version 18 (#873).
- Bumped version in `package.json` to `5.0.1`.

## V5.0.0

Version 5.0.0 is the first stable release of the 5.x line. It brings a new web interface, gradient and per-word colouring, a new render pipeline for colours and transitions, a WiFi setup portal that works without a home network, a reworked Home Assistant integration and many stability fixes. The changes in detail are listed under the release candidates rc.1 to rc.4 below.

### Upgrade notes

- Updating from 4.x resets all settings to default values (`SERNR` changed from 440 to 500). Note your hardware pins, MQTT, OpenWeatherMap and layout settings before updating.
- Updating from V5.0.0-rc.1 to rc.4 keeps all settings.
- The minute variant "Corners" was removed. The 11x11 layouts use the standard minute LEDs.

### Highlights since 4.4.0

- New web interface with a liquid glass look, light and dark mode, a sidebar on desktop and a floating tab bar on phones.
- New colour modes "Polychrom" (gradient from a primary to a secondary colour) and "Random per word", a lightweight colour wheel with colour temperature and the new mode "Fire".
- Colours and transitions are separate render stages, colour and brightness changes reach a running transition without restarting it.
- The WiFi setup portal sets the time from the connected phone and can leave the portal to run the clock without a home network.
- Home Assistant discovery per entity, MQTT connection status in the web interface, and changes from Home Assistant and the hardware buttons show up in every open web interface.
- All seven web interface languages are complete.

### Fixed since rc.4

- ESP8266 clocks showed UTC instead of local time after a restart, in winter one hour too early. The timezone is now set together with the time server.
- On iPhones with Safari 26 the shadow of the tab bar and the background light ended in a hard edge above Safari's toolbars, visible as a dark box under the tab bar (#841).

### Internal / Maintenance

- Cleaned up the web interface stylesheet without visual changes (#842).
- New desktop and phone screenshots of the web interface in the README.
- Bumped version in `package.json` to `5.0.0`.

## V5.0.0-rc.4

Fourth release candidate for 5.0.0. The web interface now stays in sync with the clock: changes from Home Assistant and the hardware buttons show up on the page, and colours, auto brightness limits and several settings are no longer lost or overwritten. All seven languages are complete.

### Upgrade notes

- Updating from V5.0.0-rc.1, rc.2 or rc.3 keeps all settings (`SERNR` is still 500). Updating from 4.x resets all settings, see the notes for rc.1.

### Fixed

- Colour, brightness, mode, effect speed, on/off and the transition settings changed via MQTT or the hardware buttons now show up in every open web interface. Before, the page kept the old colour and sent it back on the next mode change, overwriting the value from Home Assistant (#836).
- The secondary colour of the gradient is loaded into the web interface instead of showing the built-in default (#836).
- The minimum, maximum and peak of the auto brightness reach the web interface. Before, the page showed its defaults 10/80/750 and wrote them to the clock on the next change (#836).
- Colours are rounded instead of truncated when sent to the web interface, so reloading the page no longer shifts some hues, saturations and brightnesses down by one step (#836).
- The effect speed, the "It is" variant and the selected symbol are saved and survive a restart (#837, #839).
- In "Random per word" mode the foreground colour can be edited again, so the saturation and brightness of the words can be changed (#838).
- Changing a transition setting sends it to the clock once instead of twice (#835).
- On the panbachi 11x11 the earlier minute dots stay lit, and the fire and rainbow cycle modes follow the mirror settings (#832, #578).

### Improved

- Dragging the effect brightness or speed slider no longer writes to flash on every step; the value is saved once when the slider is released (#837).
- Spanish, Hungarian, Italian, Dutch and Russian are complete, including the birthday box and the newer layout options. Misnamed keys for the Dutch white type, the Russian transitions and the Spanish fireworks are fixed (#835).
- The connect and disconnect buttons and the connection status follow the selected language (#835).

### Internal / Maintenance

- Removed two unused sliders and a click handler without a button from the web interface (#835).
- i18next updated to 26.5.6, fast-uri to 3.1.9.
- Bumped version in `package.json` to `5.0.0-rc.4`.

## V5.0.0-rc.3

Third release candidate for 5.0.0. The WiFi setup portal can now set up the clock without a home network, the laser and fireworks follow the clock brightness and the random word colours survive brightness changes.

### Upgrade notes

- Updating from V5.0.0-rc.1 or rc.2 keeps all settings (`SERNR` is still 500). Updating from 4.x resets all settings, see the notes for rc.1.

### Added

- The WiFi setup portal sets the time from the connected phone and has a new "Clock" page for the foreground colour, the clock variant, the layout switches, the build type and a manual time. "Continue without WiFi" leaves the portal so the clock runs without a home network (#830, #245).
- The README documents the setup portal, running without WiFi and disabling the charging circuit of the HW-111 RTC module for CR2032 cells (#812).

### Improved

- Switched-on toggles in the web interface are green, so they are easy to tell from switched-off ones in dark mode with a white or grey clock colour.

### Fixed

- The laser and the fireworks are dimmed with the clock brightness instead of lighting up at full brightness at night (#828, #487).
- "Random per word" keeps its colours through brightness changes and minute ticks instead of turning white or rolling new colours (#829, #586).
- Text sent to Home Assistant via MQTT is escaped, so a `"` or `\` in a message or the scrolling text no longer breaks the JSON (#827).
- The timezone is applied before WiFi starts, so a manually set time is local time.

### Internal / Maintenance

- WiFiManager updated to `32655b72` (fixes a crash when the setup portal shuts down).
- New host tests for the render pipeline and the transition effects.
- Bumped version in `package.json` to `5.0.0-rc.3`.

## V5.0.0-rc.2

Second release candidate for 5.0.0. It fixes the Home Assistant discovery for openHAB and other integrations, shows the MQTT connection status and polishes the web interface.

### Upgrade notes

- Updating from V5.0.0-rc.1 keeps all settings (`SERNR` is still 500). Updating from 4.x resets all settings, see the notes for rc.1.
- The single device discovery bundle of rc.1 is migrated to per-entity configs once on the first boot. Home Assistant keeps the entities with their areas and names.

### Added

- The MQTT section of the web interface shows the connection status: connected, disconnected, server not found, server not reachable, wrong credentials, not authorised or invalid client ID.

### Improved

- Pure.css was removed from the web interface, the firmware image is about 1 KB smaller.
- Cards in the web interface no longer leave empty gaps, labels next to switches no longer wrap early.
- The page title stays on one line below the language and status pills.
- The I2C scan has its own block in the hardware pins card.
- The MQTT save button sits next to the discovery button.
- The IP address is shown on boot by default again (#781).

### Fixed

- Home Assistant discovery is published per entity again, so openHAB and other integrations that emulate the discovery find the clock again (#824).
- The README documents the per-entity discovery topics.

### Internal / Maintenance

- Updated `i18next`.
- Bumped version in `package.json` to `5.0.0-rc.2`.

## V5.0.0-rc.1

Release candidate for 5.0.0. This release brings a new web interface, gradient and per-word colouring, a new render pipeline for colours and transitions, a reworked OpenWeatherMap integration and many stability fixes.

### Upgrade notes

- All settings are reset to default values after the update (`SERNR` changed from 440 to 500). Note your hardware pins, MQTT, OpenWeatherMap and layout settings before updating.
- The minute variant "Corners" was removed. The 11x11 layouts now use the standard minute LEDs.

### Added

- New web interface with a liquid glass look, sidebar on desktop and a floating tab bar on phones.
- The web interface follows the system light or dark mode.
- New lightweight colour wheel with brightness and colour temperature, `iro.js` is no longer needed.
- New colour mode "Polychrom": gradient from a primary to a secondary colour.
- New colour mode "Random per word": every word gets its own colour.
- The gradient also works for digital clock, scrolling text, plain colour and symbols.
- New mode "Fire" with adjustable cooling and sparking.
- Brightness control for the symbol mode.
- New Swiss German layout `CH10x11ZH` (Zurich dialect).
- The seconds frame is now a generic feature with a configurable LED count.
- The web page is generated per build environment.

### Improved

- Colours and transitions are separate render stages. Colour changes are applied to a running transition without restarting it.
- The LED strip length is taken from the active layout instead of a fixed 300 LEDs.
- Language variants default to what the layout offers.
- A new hostname is applied at runtime without a reboot.
- MQTT dims both gradient colours with the brightness.
- MQTT reports the current effect and publishes the state once per Home Assistant command.
- MQTT reconnect attempts no longer freeze the display.
- OpenWeatherMap data is fetched without blocking the main loop, 8-digit city IDs are allowed and outdated forecasts are hidden.
- Mist, haze and fog are shown as clouds, cloudy forecasts as "Wolken".
- Settings from the websocket and EEPROM are validated, invalid values are rejected or reset.
- Auto brightness limits are clamped, the 10 bit ADC readout works on every ESP.
- The BH1750 sensor is only used if it is found.
- The manual is updated for 5.0.0 and lists all languages.

### Fixed

- Transitions ran upside down or mirrored on layouts with horizontal or vertical mirroring (#809).
- Mirrored symbols (e.g. note) were shown left-right swapped.
- Auto brightness never fell back to the LDR.
- The countdown ignored the selected font size.
- "vor" lit "Uhr" in the weather layout, and a translation bug in the weather layout.
- `ES08x08` layout.
- Short text payloads wiped the setting.
- Text fields in the web interface are padded by byte length, so umlauts no longer cut off text.
- The secondary colour did not turn off together with the clock.
- Minute LED colour, frame handling and several transition buffer issues after a layout change.
- OpenWeatherMap DNS lookups and header timeouts could freeze the display on ESP32.
- `RTC.begin()` is skipped when I2C is disabled.

### Internal / Maintenance

- Many classes moved out of the unity build into real `.h`/`.cpp` files (Led, Network, WiFi, i2cBus, MQTT, WebPageAdapter, HardwareButtonController, OpenWeatherMap).
- Transitions moved to `include/Transitions/`, new `ColorMatrix` buffers and word identity for colouring.
- Host unit tests for colour changes, display policy, transitions, weather mapping and more.
- Nightly firmware build on GitHub Actions.
- Removed dead code and unused settings (`transitionSpeed`, `colordrift`, `networkReboot` and more).
- Updated dependencies and fixed all open Dependabot alerts except `sprintf-js` (no fixed version available).
- Bumped version in `package.json` to `5.0.0-rc.1`.

### Known Issues

- Not yet tested on real hardware with every layout and all transitions.
- In narrow phone screens some tab labels are shortened (e.g. "Funktio…").
