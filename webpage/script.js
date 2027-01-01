"use strict";
// minified.js dependency removed
let debugMessageReconfigured = " was reconfigured.";
let websocket;
let ipEsp = "ws://192.168.4.1";
let debug = true;
let command = 1;
let hsb = [
	[0, 100, 50],
	[120, 100, 50],
	[240, 100, 50],
	[40, 100, 50]
];
let colorPosition = 0;
let effectBri = 2;
let effectSpeed = 10;
let fireCooling = 65;
let fireSparking = 120;
let langVar = [0, 0, 0, 0, 0];
let layVar = [0, 0, 0, 0, 0, 0];
let itIsVar = 0;
let hasSpecialWordHappyBirthday = 0;
let autoBrightDisplay = 0;
let autoBrightEnabled = 0;
let autoBrightInterval = null;
let autoBrightMin = 10;
let autoBrightMax = 80;
let autoBrightPeak = 750;
let transitionType = 0;
let transitionDuration = 1;
let colorize = 1;
let transitionDemo = false;

const CMD = {
	// Modes
	MODE_WORD_CLOCK: 1,
	MODE_SECONDS: 2,
	MODE_SCROLLINGTEXT: 3,
	MODE_RAINBOWCYCLE: 4,
	MODE_RAINBOW: 5,
	MODE_COLOR: 6,
	MODE_DIGITAL_CLOCK: 7,
	MODE_SYMBOL: 8,
	MODE_FIRE: 9,
	MODE_TRANSITION: 10,
	MODE_PLASMA: 11,
	MODE_STARFIELD: 12,
	MODE_AURORA: 13,
	MODE_MATRIX: 14,
	MODE_FIREWORK: 15,
	MODE_SNAKE: 16,
	MODE_CANDLE: 40,
	MODE_RADAR: 41,
	MODE_SPIRAL: 42,
	MODE_WATER_DROPS: 43,
	MODE_OCEAN: 44,
	MODE_LAVA_LAMP: 45,
	MODE_THUNDERSTORM: 46,
	MODE_KNIGHT_RIDER: 47,
	MODE_ECG: 48,

	// Settings
	SET_INITIAL_VALUES: 20,
	SET_TIME: 30,
	SET_BIRTHDAYS: 83,
	SET_LANGUAGE_VARIANT: 84,
	SET_MQTT: 85,
	SET_TIME_MANUAL: 86,
	SET_BUILDTYPE: 87,
	SET_COLORTYPE: 88,
	SET_CLOCK_TYPE: 89,
	SET_WEATHER_DATA: 90,
	SET_WHITETYPE: 91,
	SET_HOSTNAME: 92,
	SET_SETTING_SECOND: 93,
	SET_MINUTE: 94,
	SET_BRIGHTNESS: 95,
	SET_SCROLLINGTEXT: 96,
	SET_TIMESERVER: 97,
	SET_WIFI_DISABLED: 98,
	SET_WIFI_AND_RESTART: 99,
	RESET: 100,
	SET_BOOT: 101,
	SET_AUTO_BRIGHT: 102,
	SET_LAYOUT_VARIANT: 103,
	SET_MQTT_HA_DISCOVERY: 104,
	SET_SYMBOL: 105,
	SET_IT_IS_VARIANT: 106,
	SET_HARDWARE_PINS: 107,
	SET_TIMEZONE: 108,
	SET_COLORIZE: 109,
	SET_SECONDS_FRAME: 110,
	SET_FIRE: 111,
	SET_TELNET: 112,
	EDIT_SYMBOL: 113,
	SPEED: 152,

	// Requests
	REQ_CONFIG_VALUES: 200,
	REQ_COLOR_VALUES: 201,
	REQ_AUTO_BRIGHT: 203,
	REQ_TRANSITION: 204,
	REQ_MQTT_VALUES: 205,
	REQ_BIRTHDAYS: 206,
	REQ_I2C_SCAN: 207,
	REQ_SYMBOLS: 208
};

/**
 * Maps the mode to the corresponding input id on the functions page.
 *
 * @type {Map<number, String>}
 */
const MODE_TO_INPUT_ID = new Map();
MODE_TO_INPUT_ID.set(0, "mode-wordclock"); // Map CMD.IDLE to mode wordclock
MODE_TO_INPUT_ID.set(CMD.MODE_WORD_CLOCK, "mode-wordclock");
MODE_TO_INPUT_ID.set(CMD.MODE_SECONDS, "mode-seconds");
MODE_TO_INPUT_ID.set(CMD.MODE_SCROLLINGTEXT, "mode-scrollingtext");
MODE_TO_INPUT_ID.set(CMD.MODE_RAINBOWCYCLE, "mode-rainbow");
MODE_TO_INPUT_ID.set(CMD.MODE_RAINBOW, "mode-change"); // Color change
MODE_TO_INPUT_ID.set(CMD.MODE_COLOR, "mode-color");
MODE_TO_INPUT_ID.set(CMD.MODE_DIGITAL_CLOCK, "mode-digital-clock");
MODE_TO_INPUT_ID.set(CMD.MODE_SYMBOL, "mode-symbol");
MODE_TO_INPUT_ID.set(CMD.MODE_FIRE, "mode-fire");
MODE_TO_INPUT_ID.set(CMD.MODE_PLASMA, "mode-plasma");
MODE_TO_INPUT_ID.set(CMD.MODE_STARFIELD, "mode-starfield");
MODE_TO_INPUT_ID.set(CMD.MODE_AURORA, "mode-aurora");
MODE_TO_INPUT_ID.set(CMD.MODE_MATRIX, "mode-matrix");
MODE_TO_INPUT_ID.set(CMD.MODE_FIREWORK, "mode-firework");
MODE_TO_INPUT_ID.set(CMD.MODE_SNAKE, "mode-snake");
MODE_TO_INPUT_ID.set(CMD.MODE_CANDLE, "mode-candle");
MODE_TO_INPUT_ID.set(CMD.MODE_RADAR, "mode-radar");
MODE_TO_INPUT_ID.set(CMD.MODE_SPIRAL, "mode-spiral");
MODE_TO_INPUT_ID.set(CMD.MODE_WATER_DROPS, "mode-water-drops");
MODE_TO_INPUT_ID.set(CMD.MODE_OCEAN, "mode-ocean");
MODE_TO_INPUT_ID.set(CMD.MODE_LAVA_LAMP, "mode-lava-lamp");
MODE_TO_INPUT_ID.set(CMD.MODE_THUNDERSTORM, "mode-thunderstorm");
MODE_TO_INPUT_ID.set(CMD.MODE_KNIGHT_RIDER, "mode-knight-rider");
MODE_TO_INPUT_ID.set(CMD.MODE_ECG, "mode-ecg");
MODE_TO_INPUT_ID.set(CMD.MODE_TRANSITION, "mode-wordclock");

const MODE_CONTROL_STATE = {
	"mode-wordclock": { cmd: CMD.MODE_WORD_CLOCK, bri: false, speed: false, txt: false, symbol: false, fire: false },
	"mode-seconds": { cmd: CMD.MODE_SECONDS, bri: false, speed: false, txt: false, symbol: false, fire: false },
	"mode-scrollingtext": { cmd: CMD.MODE_SCROLLINGTEXT, bri: false, speed: true, txt: true, symbol: false, fire: false },
	"mode-rainbow": { cmd: CMD.MODE_RAINBOWCYCLE, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-change": { cmd: CMD.MODE_RAINBOW, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-fire": { cmd: CMD.MODE_FIRE, bri: true, speed: true, txt: false, symbol: false, fire: true },
	"mode-plasma": { cmd: CMD.MODE_PLASMA, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-starfield": { cmd: CMD.MODE_STARFIELD, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-aurora": { cmd: CMD.MODE_AURORA, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-matrix": { cmd: CMD.MODE_MATRIX, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-firework": { cmd: CMD.MODE_FIREWORK, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-snake": { cmd: CMD.MODE_SNAKE, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-candle": { cmd: CMD.MODE_CANDLE, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-radar": { cmd: CMD.MODE_RADAR, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-spiral": { cmd: CMD.MODE_SPIRAL, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-water-drops": { cmd: CMD.MODE_WATER_DROPS, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-ocean": { cmd: CMD.MODE_OCEAN, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-lava-lamp": { cmd: CMD.MODE_LAVA_LAMP, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-thunderstorm": { cmd: CMD.MODE_THUNDERSTORM, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-knight-rider": { cmd: CMD.MODE_KNIGHT_RIDER, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-ecg": { cmd: CMD.MODE_ECG, bri: true, speed: true, txt: false, symbol: false, fire: false },
	"mode-color": { cmd: CMD.MODE_COLOR, bri: false, speed: false, txt: false, symbol: false, fire: false },
	"mode-digital-clock": { cmd: CMD.MODE_DIGITAL_CLOCK, bri: false, speed: false, txt: false, symbol: false, fire: false },
	"mode-symbol": { cmd: CMD.MODE_SYMBOL, bri: true, speed: false, txt: false, symbol: true, fire: false }
};

// data that gets send back to the esp
const DATA_TEXT_SLOT_BYTES = 30;
const DATA_TEXT_MAX_BYTES = DATA_TEXT_SLOT_BYTES - 1;
const DEFAULT_TIMEZONE = "CET-1CEST,M3.5.0,M10.5.0/3";

// color sliders
let colorSendTimer = null;
let colorSendPending = false;

/**
 * Indicates local development of the webinterface.
 * @returns {boolean|boolean}
 */
function isLocalEnvironment() {
	// location.host will be an empty string if loading the HTML from file:/// protocol.
	return location.host === "" || location.host.includes("localhost");
}
function initConfigValues() {

	// Load from hardcoded IP when doing development locally.
	if (isLocalEnvironment()) {
		ipEsp = "ws://192.168.2.167/";
	} else {
		ipEsp = `ws://${location.host}`;
	}

	debug = true;
	command = 1;
	hsb = [
		[0, 100, 50],
		[120, 100, 50],
		[240, 100, 50],
		[40, 100, 50]
	];
	effectBri = 2;
	effectSpeed = 10;
	fireCooling = 65;
	fireSparking = 120;
	langVar = [0, 0, 0, 0, 0];
	layVar = [0, 0, 0, 0, 0, 0];
	itIsVar = 0;
	hasSpecialWordHappyBirthday = 0;
	autoBrightDisplay = 0;
	autoBrightEnabled = 0;
	autoBrightMin = 10;
	autoBrightMax = 80;
	autoBrightPeak = 750;
	transitionType = 0;
	transitionDuration = 1;
	colorize = 1;
	transitionDemo = false;
}

function debugMessage(debugMessage, someObject) {
	if (debug === true) {

		if (console !== undefined) {
			if (someObject) {
				console.log(debugMessage, someObject);
			} else {
				console.log(debugMessage);
			}
		}

		const outputEl = document.getElementById("output");
		if (outputEl) outputEl.textContent = debugMessage;
	}
}

function applyColorizeMode() {
	const showSecondary = Number(colorize) === 1;

	const secondary = document.querySelector("label[for='colorwheel-gradient']");
	if (secondary) secondary.style.display = showSecondary ? "" : "none";

	setI18nText(document.querySelector("label[for='colorwheel-foreground'] span[data-i18next]"),
		showSecondary ? "functions.color.primary" : "functions.color.foreground");

	// The wheel must not keep editing a swatch that just disappeared.
	if (colorPosition === 3 && !showSecondary) {
		colorPosition = 1;
		const background = document.getElementById("colorwheel-background");
		if (background) background.checked = true;
		setColors();
	}
}

function enableSpecific(cls, enbl) {
	let items = document.getElementsByClassName(cls);
	for (const item of items) {
		item.style.display = enbl ? "" : "none";
	}
}

function updateMinuteOptions(supportedMinuteVariants) {
	const selectobject = document.getElementById("show-minutes");
	if (!selectobject || supportedMinuteVariants === undefined) return;

	for (const option of selectobject.options) {
		const supported = (supportedMinuteVariants & (1 << Number(option.value))) !== 0;
		option.disabled = !supported;
		option.hidden = !supported;
	}

	const selectedOption = selectobject.selectedOptions[0];
	if (selectedOption && selectedOption.disabled) {
		selectobject.value = "0";
	}
}

function supportsMinuteDirection(supportedMinuteVariants) {
	const led4x = 1 << 1;
	const led7x = 1 << 2;
	return (supportedMinuteVariants & (led4x | led7x)) !== 0;
}

function translate(key) {
	return (window.i18next && i18next.isInitialized) ? i18next.t(key) : key;
}

function setI18nText(element, key) {
	if (!element) return;
	element.dataset.i18next = key;
	if (window.i18next && i18next.isInitialized) {
		element.innerHTML = i18next.t(key);
	}
}

const MQTT_STATUSES = ["not-configured", "connected", "disconnected", "server-not-found",
	"unreachable", "bad-credentials", "unauthorized", "bad-client-id", "refused"];

function setMqttStatus(status) {
	const el = document.getElementById("mqtt-status");
	if (!el) return;
	const known = MQTT_STATUSES.includes(status) ? status : "not-configured";
	el.dataset.status = known;
	setI18nText(document.getElementById("mqtt-status-text"), "smart-home.mqtt.status-" + known);
}

function setConnectionState(online) {
	const conn = document.getElementById("conn");
	if (conn) conn.classList.toggle("online", online);
	setI18nText(document.getElementById("conn-text"), online ? "status.online" : "status.offline");
}

function initWebsocket() {
	websocket = new WebSocket(ipEsp);

	websocket.onopen = function(event) {

		setConnectionState(true);

		const statusEl = document.getElementById("status");
		if (statusEl) {
			statusEl.classList.add("online");
			statusEl.classList.remove("offline");
			statusEl.value = translate("status.online");
		}

		document.querySelectorAll(".status-button").forEach(btn => {
			setI18nText(btn, "settings.status.disconnect");
			btn.value = "1";
		});

		const connLostEl = document.getElementById("section-connection-lost");
		if (connLostEl) connLostEl.style.display = "none";

		debugMessage("The connection with the websocket has been established.", event);

		sendCmd(CMD.REQ_COLOR_VALUES);
		sendCmd(CMD.REQ_TRANSITION);
		sendCmd(CMD.REQ_CONFIG_VALUES);
		sendCmd(CMD.REQ_AUTO_BRIGHT);
		sendCmd(CMD.REQ_SYMBOLS);
	};

	websocket.onclose = function(event) {

		setConnectionState(false);

		const statusEl = document.getElementById("status");
		if (statusEl) {
			statusEl.classList.remove("online");
			statusEl.classList.add("offline");
			statusEl.value = translate("status.offline");
		}

		document.querySelectorAll(".status-button").forEach(btn => {
			setI18nText(btn, "settings.status.connect");
			btn.value = "0";
		});

		const connLostEl = document.getElementById("section-connection-lost");
		if (connLostEl) connLostEl.style.display = "block";

		autoBrightStop();

		debugMessage(`The connection with the websocket was closed (code ${event.code}).`, event);
	};

	websocket.onmessage = function(event) {

		let data = JSON.parse(event.data);

		debugMessage(`WebSocket response arrived (command ${data.command}).`, data);

		switch (data.command) {
			case "mqtt": {
				document.getElementById("mqtt-port").value = data.MQTT_Port;
				document.getElementById("mqtt-server").value = data.MQTT_Server;
				document.getElementById("mqtt-state").checked = data.MQTT_State;
				document.getElementById("mqtt-user").value = data.MQTT_User;
				document.getElementById("mqtt-pass").value = data.MQTT_Pass;
				document.getElementById("mqtt-clientid").value = data.MQTT_ClientId;
				document.getElementById("mqtt-topic").value = data.MQTT_Topic;
				setMqttStatus(data.MQTT_Status);
				break;
			}
			case "mqtt-status":
				setMqttStatus(data.status);
				break;
			case "scrolltext":
				document.getElementById("scrollingtext").value = data.scrolling_text;
				break;
			case "autobright":
				applyAutoBrightEnabled(data.value);
				break;
			case "birthdays":
				hasSpecialWordHappyBirthday = data.hasSpecialWordHappyBirthday;
				for (let i = 0; i < 5; i++) {
					const el = document.getElementById(`birthdays-date${i}`);
					if (el) el.value = data[`birthdayDate${i}`];
				}
				break;

			case "config": {
				document.getElementById("ssid").value = data.ssid;
				document.getElementById("timeserver").value = data.timeserver;
				document.getElementById("timezone").value = data.timezone || DEFAULT_TIMEZONE;
				document.getElementById("hostname").value = data.hostname;
				document.querySelectorAll(".hostname").forEach(el => { el.textContent = data.hostname; });
				document.getElementById("scrollingtext").value = data.scrollingText;

				[6, 8, 12, 16, 18, 20, 22, 24].forEach(h => {
					const el = document.getElementById(`brightness-${h}`);
					if (el) el.value = data[`h${h}`];
				});

				for (let i = 0; i < 5; i++) {
					const langVarEl = document.getElementById(`langvar-${i}`);
					if (langVarEl) langVarEl.value = data[`langVar${i}`];
				}

				for (let i = 0; i < 6; i++) {
					const layvarEl = document.getElementById(`layvar-${i}`);
					if (layvarEl) layvarEl.checked = data[`layVar${i}`];
				}

				itIsVar = data.itIsVariant;
				document.getElementById("it-is-variant").value = data.itIsVariant;
				document.getElementById("slider-brightness").value = data.effectBri;
				document.getElementById("slider-speed").value = data.effectSpeed;
				fireCooling = data.fireCooling;
				fireSparking = data.fireSparking;
				document.getElementById("slider-fire-cooling").value = fireCooling;
				document.getElementById("slider-fire-sparking").value = fireSparking;
				setSliders();
				document.getElementById("show-seconds").value = data.secondVariant;
				document.getElementById("show-minutes").value = data.minuteVariant;
				updateMinuteOptions(data.supportedMinuteVariants);

				document.getElementById("owm-api-key").value = data.apiKey;
				document.getElementById("owm-city-id").value = data.cityid;

				hasSpecialWordHappyBirthday = data.hasSpecialWordHappyBirthday;
				document.getElementById("front-layout").value = data.clockTypeDef;
				document.getElementById("seconds-frame-led-count").value = data.secondsFrameLedCount;
				document.getElementById("buildtype").value = data.buildtype;
				document.getElementById("whitetype").value = data.wType;
				document.getElementById("colortype").value = data.colortype;
				setSelectedSymbol(data.activeSymbol || data.bitmapSymbol);
				document.getElementById("led-pin").value = data.ledPin;
				document.getElementById("power-button-pin").value = data.powerButtonPin;
				document.getElementById("mode-button-pin").value = data.modeButtonPin;
				document.getElementById("speed-button-pin").value = data.speedButtonPin;
				document.getElementById("i2c-sda-pin").value = data.i2cSdaPin;
				document.getElementById("i2c-scl-pin").value = data.i2cSclPin;

				document.getElementById("boot-show-led-blink").checked = data.bootLedBlink;
				document.getElementById("boot-show-led-sweep").checked = data.bootLedSweep;
				document.getElementById("boot-show-wifi").checked = data.bootShowWifi;
				document.getElementById("boot-show-ip").checked = data.bootShowIP;
				document.getElementById("telnet-enabled").checked = data.telnetEnabled;
				enableSpecific("specific-telnet", data.telnetAvailable);

				enableSpecific("specific-layout-0", !data.isRomanLanguage);
				enableSpecific("specific-layout-2", data.hasDreiviertel);
				enableSpecific("specific-layout-3", data.hasTwenty && data.clockTypeDef !== 4);
				enableSpecific("specific-supports-frame", data.supportsSecondsFrame);
				enableSpecific("specific-layout-5", data.hasWeatherLayout);

				// clockTypeDef 4 is EN10x11, doesn't need the options of layout 1 and 3, but needs its own layout 6.
				enableSpecific("specific-layout-6", data.clockTypeDef === 4);
				enableSpecific("specific-layout-1", data.clockTypeDef !== 4);

				enableSpecific("specific-layout-7", data.hasSecondsFrame);
				enableSpecific("specific-colortype-4", data.colortype === 5);
				enableSpecific("specific-minute-direction", supportsMinuteDirection(data.supportedMinuteVariants));

				applyAutoBrightEnabled(data.autoBrightEnabled);
				document.getElementById("auto-bright-min").value = autoBrightMin;
				document.getElementById("auto-bright-max").value = autoBrightMax;
				document.getElementById("auto-bright-peak").value = autoBrightPeak;
				updateAutoBrightValues();
				break;
			}
			case "i2c-scan": {
				const result = document.getElementById("i2c-scan-result");
				if (!result) break;

				if (data.status === "disabled") {
					result.value = i18next.t("settings.hardware-pins.i2c-disabled");
				} else if (data.status === "invalid") {
					result.value = i18next.t("settings.hardware-pins.i2c-invalid");
				} else if (data.addresses.length === 0) {
					result.value = i18next.t("settings.hardware-pins.i2c-none");
				} else {
					result.value = `${i18next.t("settings.hardware-pins.i2c-found")} ${data.addresses.join(", ")}`;
				}
				break;
			}
			case "symbols": {
				currentLayoutRows = data.rows;
				currentLayoutCols = data.cols;
				setCustomSymbols(data.customSymbols || [], data.activeSymbol, loadedSymbolPreviews);
				const editor = document.getElementById("symbol-editor");
				if (symbolEditorOpenRequested || (editor && !editor.hidden && symbolEditorName === data.activeSymbol)) {
					showSymbolEditor(data.activeSymbol, data.rows, data.cols,
						bitmapToLeds(data.activeBitmap || [], data.rows, data.cols));
					symbolEditorOpenRequested = false;
				}
				break;
			}
			case "symbolPreview": {
				loadedSymbolPreviews = loadedSymbolPreviews.filter(preview => preview.name !== data.name);
				loadedSymbolPreviews.push({ name: data.name, bitmap: data.bitmap || [] });
				renderSymbolCardPreview(data.name, data.bitmap || [], data.cols);
				break;
			}
			case "set": {
				hsb[0] = [data.hsb00, data.hsb01, data.hsb02];
				hsb[1] = [data.hsb10, data.hsb11, data.hsb12];
				if (data.hsb20 !== undefined && data.hsb21 !== undefined && data.hsb22 !== undefined) {
					hsb[2] = [data.hsb20, data.hsb21, data.hsb22];
				}
				if (data.hsb30 !== undefined && data.hsb31 !== undefined && data.hsb32 !== undefined) {
					hsb[3] = [data.hsb30, data.hsb31, data.hsb32];
				}
				effectBri = data.effectBri;
				effectSpeed = data.effectSpeed;
				hasSpecialWordHappyBirthday = data.hasSpecialWordHappyBirthday;
				setSelectedSymbol(data.activeSymbol || data.bitmapSymbol);

				command = data.prog === 0 ? CMD.MODE_WORD_CLOCK : data.prog;
				const inputID = MODE_TO_INPUT_ID.get(data.prog);
				debugMessage(`Mode is ${data.prog} (${inputID})`);

				const inputEl = document.getElementById(inputID);
				if (inputEl && !inputEl.checked) {
					inputEl.checked = true;
					showCategoryOfSelectedMode();
				}

				setSliders();
				setColors();
				enableSpecific("specific-colortype-4", data.colortype === 5);
				enableSpecific("specific-layout-7", data.hasSecondsFrame);
				setElementsForFunctionsMenu();
				break;
			}
			case "transition":
				transitionType = data.transitionType;
				transitionDuration = data.transitionDuration;
				transitionDemo = data.transitionDemo;
				colorize = data.colorize;
				setElementsForFunctionsMenu();
				break;

			case "autoBright":
				document.getElementById("auto-bright-enabled").value = data.autoBrightEnabled;
				document.getElementById("auto-bright-sensor").value = data.autoBrightSensor;
				document.getElementById("auto-bright-source").value = data.autoBrightSource || "";
				document.getElementById("auto-bright-gain").value = data.autoBrightGain;
				if (data.autoBrightMin !== undefined && data.autoBrightMax !== undefined && data.autoBrightPeak !== undefined) {
					autoBrightMin = data.autoBrightMin;
					autoBrightMax = data.autoBrightMax;
					autoBrightPeak = data.autoBrightPeak;
					document.getElementById("auto-bright-min").value = autoBrightMin;
					document.getElementById("auto-bright-max").value = autoBrightMax;
					document.getElementById("auto-bright-peak").value = autoBrightPeak;
					updateAutoBrightValues();
				}

				if (data.autoBrightEnabled === 1) {
					autoBrightUpdater();
				} else {
					autoBrightStop();
				}
				break;
		}
	};
	websocket.onerror = function(event) {
		debugMessage("An error occurred while connecting to the websocket.", event);
	};
}

function hsvToHex(hue, saturation, value) {
	const sat = saturation / 100;
	const val = value / 100;
	const channel = offset => {
		const sector = (offset + hue / 60) % 6;
		const level = Math.round(255 * (val - val * sat * Math.max(0, Math.min(sector, 4 - sector, 1))));
		return level.toString(16).padStart(2, "0");
	};
	return `#${channel(5)}${channel(3)}${channel(1)}`;
}

function hexToHsv(hex) {
	const rgb = parseInt(hex.slice(1), 16);
	const red = (rgb >> 16 & 255) / 255;
	const green = (rgb >> 8 & 255) / 255;
	const blue = (rgb & 255) / 255;
	const max = Math.max(red, green, blue);
	const delta = max - Math.min(red, green, blue);
	let hue = 0;
	if (delta) {
		if (max === red) {
			hue = ((green - blue) / delta + 6) % 6;
		} else if (max === green) {
			hue = (blue - red) / delta + 2;
		} else {
			hue = (red - green) / delta + 4;
		}
	}
	return [Math.round(hue * 60), max ? Math.round(delta / max * 100) : 0, Math.round(max * 100)];
}

/**
 * Sends the edited color, but at most every 50 ms while a slider is dragged. The last value is always sent.
 */
function queueColorSend() {
	if (colorSendTimer) {
		colorSendPending = true;
		return;
	}
	sendColorData(command);
	colorSendTimer = setTimeout(function() {
		colorSendTimer = null;
		if (colorSendPending) {
			colorSendPending = false;
			queueColorSend();
		}
	}, 50);
}

function changeColor(hue, saturation, value) {
	hsb[colorPosition] = [hue, saturation, value];
	setColors();
	queueColorSend();
}

function clearSwatchSelection() {
	document.querySelectorAll(".swatch.selected").forEach(el => el.classList.remove("selected"));
}

/**
 * The page accent follows the foreground color. The stylesheet picks a lightness that stays readable in each theme.
 */
function updateAccent() {
	const hue = hsb[0][0];
	const saturation = Math.min(hsb[0][1], 90);
	const rootStyle = document.documentElement.style;
	rootStyle.setProperty("--accent-h", hue);
	rootStyle.setProperty("--accent-s", `${saturation}%`);
}

function setColors() {
	const [hue, saturation, value] = hsb[colorPosition];
	const wheel = document.getElementById("color-wheel");
	const valInput = document.getElementById("color-val");
	if (!wheel || !valInput) return;

	// Hue runs clockwise from the right edge, saturation grows from the center.
	const radius = saturation / 2;
	const thumb = document.getElementById("wheel-thumb");
	thumb.style.left = `${50 + radius * Math.cos(hue * Math.PI / 180)}%`;
	thumb.style.top = `${50 + radius * Math.sin(hue * Math.PI / 180)}%`;
	thumb.style.background = hsvToHex(hue, saturation, 100);

	const hex = hsvToHex(hue, saturation, value);
	wheel.setAttribute("aria-valuenow", hue);
	wheel.setAttribute("aria-valuetext", hex);
	valInput.value = value;
	valInput.style.setProperty("--track", `linear-gradient(90deg, #000, ${hsvToHex(hue, saturation, 100)})`);

	document.getElementById("color-hex").textContent = hex.toUpperCase();
	document.getElementById("color-current").style.background = hex;
	document.getElementById("color-val-value").textContent = value;
	document.querySelectorAll("[data-dot]").forEach(dot => {
		dot.style.background = hsvToHex(...hsb[dot.dataset.dot]);
	});

	// Only the areas around the words can be switched off completely.
	document.getElementById("color-off").hidden = colorPosition === 0 || colorPosition === 3;
	updateAccent();
}

/**
 * Approximates the color of a black body at the given temperature (after Tanner Helland).
 *
 * @param {number} kelvin 1000 to 40000
 * @returns {string} hex color
 */
function kelvinToHex(kelvin) {
	const temp = kelvin / 100;
	let red = 255;
	let green;
	let blue = 255;
	if (temp <= 66) {
		green = 99.4708025861 * Math.log(temp) - 161.1195681661;
		if (temp <= 19) {
			blue = 0;
		} else {
			blue = 138.5177312231 * Math.log(temp - 10) - 305.0447927307;
		}
	} else {
		red = 329.698727446 * Math.pow(temp - 60, -0.1332047592);
		green = 288.1221695283 * Math.pow(temp - 60, -0.0755148492);
	}
	return "#" + [red, green, blue]
		.map(level => Math.max(0, Math.min(255, Math.round(level))).toString(16).padStart(2, "0"))
		.join("");
}

function setSliders() {
	const briSlider = document.getElementById("slider-brightness");
	if (briSlider) briSlider.value = effectBri;
	const speedSlider = document.getElementById("slider-speed");
	if (speedSlider) speedSlider.value = effectSpeed;

	const briValue = document.getElementById("slider-brightness-value");
	if (briValue) briValue.textContent = effectBri;
	const speedValue = document.getElementById("slider-speed-value");
	if (speedValue) speedValue.textContent = effectSpeed;
	const coolingValue = document.getElementById("slider-fire-cooling-value");
	if (coolingValue) coolingValue.textContent = fireCooling;
	const sparkingValue = document.getElementById("slider-fire-sparking-value");
	if (sparkingValue) sparkingValue.textContent = fireSparking;
}

function sendSpeedData(persist) {
	sendCmd(CMD.SPEED, nstr(effectSpeed) + nstr(persist ? 1 : 0));
}

function sendFireData(persist) {
	sendCmd(CMD.SET_FIRE, nstr(fireCooling) + nstr(fireSparking) + nstr(persist ? 1 : 0));
}

function setSelectedSymbol(symbolValue) {
	const symbolEl = document.querySelector(`input[name='symbol-choice'][value='${symbolValue}']`);
	if (symbolEl) symbolEl.checked = true;
}

const BUILTIN_SYMBOLS = ["WiFi", "Fire1", "Fire2", "Fire3", "Fire4", "Fire5", "Fire6", "Heart", "Smiley", "Note", "Snowflake", "Mail", "Bell", "Stop", "Standby"];
let symbolEditorName = "";
let symbolEditorRows = 0;
let symbolEditorCols = 0;
let symbolEditorOpenRequested = false;
let currentLayoutRows = 0;
let currentLayoutCols = 0;
let loadedCustomSymbols = [];
let loadedSymbolPreviews = [];

function setCustomSymbols(names = [], activeSymbol = "", previews = []) {
	const form = document.getElementById("symbol-form");
	if (!form) return;
	loadedCustomSymbols = [...names];
	loadedSymbolPreviews = previews;
	const previewByName = new Map(previews.map(preview => [preview.name, preview]));
	form.replaceChildren();
	[...BUILTIN_SYMBOLS, ...names].forEach(name => {
		const label = document.createElement("label");
		label.className = "radio-select symbol-select";
		label.title = name;
		const input = document.createElement("input");
		input.type = "radio";
		input.name = "symbol-choice";
		input.value = name;
		input.setAttribute("aria-label", name);
		const preview = document.createElement("span");
		preview.className = "symbol-card-preview";
		const text = document.createElement("span");
		text.textContent = name;
		label.append(input, preview, text);
		form.appendChild(label);
	});
	previewByName.forEach((preview, name) => renderSymbolCardPreview(name,
		preview.bitmap || [], currentLayoutCols));
	setSelectedSymbol(activeSymbol);
}

function renderSymbolCardPreview(name, bitmap, cols) {
	const input = [...document.querySelectorAll("input[name='symbol-choice']")]
		.find(candidate => candidate.value === name);
	const preview = input ? input.closest("label").querySelector(".symbol-card-preview") : null;
	if (!preview) return;
	preview.style.setProperty("--preview-cols", cols || 11);
	preview.replaceChildren();
	for (let row = 0; row < bitmap.length; row++) {
		for (let col = 0; col < cols; col++) {
			const pixel = document.createElement("i");
			if (((bitmap[row] || 0) & (2 ** col)) !== 0) pixel.className = "active";
			preview.appendChild(pixel);
		}
	}
}

function showSymbolEditor(name, rows, cols, leds = []) {
	const editor = document.getElementById("symbol-editor");
	const matrix = document.getElementById("symbol-matrix");
	if (!editor || !matrix || !name || !rows || !cols) return;
	symbolEditorName = name;
	symbolEditorRows = rows;
	symbolEditorCols = cols;
	document.getElementById("symbol-editor-title").textContent = `${name} (${cols} × ${rows})`;
	matrix.style.setProperty("--symbol-cols", cols);
	matrix.replaceChildren();
	const active = new Set(leds);
	for (let index = 0; index < rows * cols; index++) {
		const pixel = document.createElement("button");
		pixel.type = "button";
		pixel.className = "symbol-pixel";
		pixel.dataset.index = index;
		pixel.setAttribute("aria-label", `LED ${index}`);
		pixel.setAttribute("aria-pressed", active.has(index) ? "true" : "false");
		pixel.addEventListener("click", () => pixel.setAttribute(
			"aria-pressed", pixel.getAttribute("aria-pressed") === "true" ? "false" : "true"));
		matrix.appendChild(pixel);
	}
	document.getElementById("symbol-reset").textContent =
		BUILTIN_SYMBOLS.includes(name) ? "Auf Standard zurücksetzen" : "Symbol löschen";
	editor.hidden = false;
}

function selectedSymbolLeds() {
	return [...document.querySelectorAll("#symbol-matrix .symbol-pixel[aria-pressed='true']")]
		.map(pixel => Number(pixel.dataset.index));
}

function bitmapToLeds(bitmap, rows, cols) {
	const leds = [];
	for (let row = 0; row < rows; row++) {
		for (let col = 0; col < cols; col++) {
			if (((bitmap[row] || 0) & (2 ** col)) !== 0) leds.push(row * cols + col);
		}
	}
	return leds;
}

function sendSymbolEdit(reset = false) {
	if (!symbolEditorName) return;
	const deletingCustom = reset && !BUILTIN_SYMBOLS.includes(symbolEditorName);
	const payload = { name: symbolEditorName, leds: reset ? [] : selectedSymbolLeds() };
	if (reset) payload.reset = true;
	symbolEditorOpenRequested = !deletingCustom;
	sendCmd(CMD.EDIT_SYMBOL, JSON.stringify(payload));
	if (deletingCustom) {
		const selectedCard = document.querySelector(
			`input[name='symbol-choice'][value='${symbolEditorName}']`);
		if (selectedCard) selectedCard.closest("label").remove();
		document.getElementById("symbol-editor").hidden = true;
		symbolEditorName = "";
	}
	window.setTimeout(() => sendCmd(CMD.REQ_SYMBOLS), 150);
}

function getSelectedMode() {
	return document.querySelector("input[name='mode']:checked");
}

function showModeCategory(category) {
	document.getElementById(`mode-category-${category}`).checked = true;
	document.querySelectorAll(".mode-group").forEach(group => {
		group.hidden = group.dataset.category !== category;
	});
}

function showCategoryOfSelectedMode() {
	const activeCategory = getSelectedMode().closest(".mode-group").dataset.category;
	document.querySelectorAll("input[name='mode-category']").forEach(input => {
		input.setAttribute("aria-current", input.value === activeCategory);
	});
	showModeCategory(activeCategory);
}

function getSelectedModeControlState() {
	const selectedMode = getSelectedMode();
	return selectedMode ? MODE_CONTROL_STATE[selectedMode.id] : MODE_CONTROL_STATE["mode-wordclock"];
}

function setModeSpecificControls(selected) {
	document.querySelectorAll(".brightness").forEach(el => { el.style.display = selected.bri ? "grid" : "none"; });
	document.querySelectorAll(".speed").forEach(el => { el.style.display = selected.speed ? "grid" : "none"; });
	document.querySelectorAll(".fire").forEach(el => { el.style.display = selected.fire ? "grid" : "none"; });
	document.querySelectorAll(".functions-settings").forEach(el => { el.style.display = (selected.bri || selected.speed || selected.fire) ? "block" : "none"; });
	document.querySelectorAll(".text").forEach(el => { el.style.display = selected.txt ? "grid" : "none"; });
	document.querySelectorAll(".symbol").forEach(el => { el.style.display = selected.symbol ? "block" : "none"; });
}

function setElementsForFunctionsMenu() {
	const modeWordclock = document.getElementById("mode-wordclock");
	const isWordclockChecked = modeWordclock && modeWordclock.checked;
	setModeSpecificControls(getSelectedModeControlState());

	const transitionBox = document.getElementById("transition-box");
	if (transitionBox) {
		transitionBox.style.display = isWordclockChecked ? "block" : "none";
	}

	const functionsBirthdays = document.getElementById("functions-birthdays");
	if (functionsBirthdays) {
		functionsBirthdays.style.display = (hasSpecialWordHappyBirthday === true && isWordclockChecked) ? "block" : "none";
	}

	const transitionTypes = document.getElementById("transition-types");
	if (transitionTypes) transitionTypes.value = transitionType;

	const transitionDurationEl = document.getElementById("transition-duration");
	if (transitionDurationEl) transitionDurationEl.value = transitionDuration;

	const colorizeModeEl = document.getElementById("colorize-mode");
	if (colorizeModeEl) colorizeModeEl.value = colorize;
	applyColorizeMode();

	const transitionDemoEl = document.getElementById("transition-demo");
	if (transitionDemoEl) transitionDemoEl.checked = transitionDemo;
}

function updateManualTimeInput() {
	const currentDate = new Date();
	const hours = currentDate.getHours().toString().padStart(2, "0");
	const minutes = currentDate.getMinutes().toString().padStart(2, "0");
	const timeEl = document.getElementById("time");
	if (timeEl) timeEl.value = `${hours}:${minutes}`;
}

function updateAutoBrightValues() {
	["min", "max", "peak"].forEach(name => {
		document.getElementById(`auto-bright-${name}-value`).textContent = document.getElementById(`auto-bright-${name}`).value;
	});
}

function applyAutoBrightEnabled(enabled) {
	autoBrightEnabled = Number(enabled);
	const autoBrightSelect = document.getElementById("auto-bright-enabled");
	if (autoBrightSelect) autoBrightSelect.value = autoBrightEnabled;
	enableSpecific("specific-layout-brightness-man", autoBrightEnabled !== 1);
	enableSpecific("specific-layout-brightness-auto", autoBrightEnabled === 1);
	if (autoBrightEnabled === 1) {
		autoBrightUpdater();
	} else {
		autoBrightStop();
	}
}

function autoBrightUpdater() {
	if (autoBrightInterval !== null || (autoBrightEnabled !== 1 && autoBrightEnabled !== "1")) {
		return;
	}
	autoBrightInterval = setInterval(function() {
		const autoBrightEl = document.getElementById("auto-bright-enabled");
		if (autoBrightEl && autoBrightEl.value === "1") {
			sendCmd(CMD.REQ_AUTO_BRIGHT);
		}
	}, 1000);
	debugMessage(`Start timer autoBrightInterval with ID ${autoBrightInterval}`);
}

function autoBrightStop() {
	if (autoBrightInterval === null) {
		return;
	}
	debugMessage(`Stop timer autoBrightInterval with ID ${autoBrightInterval}`);
	clearInterval(autoBrightInterval);
	autoBrightInterval = null;
}

function nstr5(number) {
	return Math.round(number).toString().padStart(5, "0");
}

function nstr4(number) {
	return Math.round(number).toString().padStart(4, "0");
}

function nstr(number) {
	return Math.round(number).toString().padStart(3, "0");
}

function utf8ByteLength(string) {
	return new TextEncoder().encode(string).length;
}

function truncateToByteLength(string, maxByteLength) {
	let byteLength = 0;
	let truncated = "";
	for (const character of string) {
		const characterBytes = utf8ByteLength(character);
		if (byteLength + characterBytes > maxByteLength) {
			break;
		}
		byteLength += characterBytes;
		truncated += character;
	}
	return truncated;
}

function getPaddedString(string, slotByteLength) {
	const truncated = truncateToByteLength(string, slotByteLength);
	return truncated + " ".repeat(slotByteLength - utf8ByteLength(truncated));
}

function getPaddedTextField(string) {
	return getPaddedString(truncateToByteLength(string, DATA_TEXT_MAX_BYTES), DATA_TEXT_SLOT_BYTES);
}

function limitInputToTextFieldBytes(input) {
	if (!input) {
		return;
	}

	input.setAttribute("maxlength", DATA_TEXT_MAX_BYTES);
	input.addEventListener("input", function() {
		const limited = truncateToByteLength(input.value, DATA_TEXT_MAX_BYTES);
		if (limited !== input.value) {
			const cursor = input.selectionStart;
			input.value = limited;
			if (cursor !== null) {
				const position = Math.min(cursor, limited.length);
				input.setSelectionRange(position, position);
			}
		}
	});
}

function limitTextFieldInputs() {
	const ids = ["mqtt-server", "mqtt-user", "mqtt-pass", "mqtt-clientid", "mqtt-topic",
		"timeserver", "timezone", "hostname", "scrollingtext"];
	ids.forEach(id => limitInputToTextFieldBytes(document.getElementById(id)));
}

function sendCmd(command, addData = "") {
	let data = nstr(command) + addData;
	debugMessage(`Send data: '${data}'`);
	if (websocket && websocket.readyState === WebSocket.OPEN) {
		websocket.send(data);
	}
}

function sendBrightnessData(persist) {
	let payload = "";
	[6, 8, 12, 16, 18, 20, 22, 24].forEach(h => {
		let val = document.getElementById(`brightness-${h}`).value;
		window[`h${h}`] = val;
		payload += nstr(val);
	});
	sendCmd(CMD.SET_BRIGHTNESS, payload + nstr(effectBri) + nstr(persist ? 1 : 0));
	debugMessage(`Brightness${debugMessageReconfigured}`);
}

function sendColorData(command, addData = "") {
	sendCmd(command, nstr(colorPosition) +
	nstr(hsb[colorPosition][0]) +
	nstr(hsb[colorPosition][1]) +
	nstr(hsb[colorPosition][2]) +
	nstr(effectBri) +
	nstr(effectSpeed));
}

function showRebootRecommendedBanner() {
	const rebootRecommendedEl = document.getElementById("section-reboot-recommended");
	if (rebootRecommendedEl) rebootRecommendedEl.style.display = "block";
}

function hideRebootRecommendedBanner() {
	const rebootRecommendedEl = document.getElementById("section-reboot-recommended");
	if (rebootRecommendedEl) rebootRecommendedEl.style.display = "none";
}

const MASONRY_ROW_HEIGHT = 2;

function layoutMasonry(section) {
	const boxes = Array.from(section.children);
	const columns = getComputedStyle(section).gridTemplateColumns.split(" ").length;
	const masonry = !section.hidden && columns > 1;
	section.classList.toggle("masonry", masonry);
	if (!masonry) {
		boxes.forEach(box => { box.style.gridRowEnd = ""; });
		return;
	}
	const gap = parseFloat(getComputedStyle(section).columnGap) || 0;
	boxes.forEach(box => {
		const height = box.getBoundingClientRect().height;
		box.style.gridRowEnd = height ? `span ${Math.ceil((height + gap) / MASONRY_ROW_HEIGHT)}` : "";
	});
}

function initMasonry() {
	const pending = new Set();
	const observer = new ResizeObserver(entries => {
		entries.forEach(entry => {
			const section = entry.target.closest(".section");
			if (section) pending.add(section);
		});
		requestAnimationFrame(() => {
			pending.forEach(layoutMasonry);
			pending.clear();
		});
	});
	document.querySelectorAll(".section").forEach(section => {
		observer.observe(section);
		Array.from(section.children).forEach(box => observer.observe(box));
	});
}

// Replaced $.ready with DOMContentLoaded
document.addEventListener("DOMContentLoaded", function() {

	initMasonry();
	initConfigValues();
	setSliders();
	setElementsForFunctionsMenu();
	limitTextFieldInputs();
	initWebsocket();
	setColors();

	document.querySelectorAll("input[name='colorwheel']").forEach(input => {
		input.addEventListener("change", function(event) {
			colorPosition = Number(event.target.value);
			debugMessage(`colorPosition: ${colorPosition}`);
			clearSwatchSelection();
			setColors();
		});
	});

	const wheel = document.getElementById("color-wheel");

	function pickFromWheel(event) {
		const rect = wheel.getBoundingClientRect();
		const radius = rect.width / 2;
		const dx = event.clientX - rect.left - radius;
		const dy = event.clientY - rect.top - radius;
		const hue = Math.round((Math.atan2(dy, dx) * 180 / Math.PI + 360) % 360);
		const saturation = Math.round(Math.min(1, Math.hypot(dx, dy) / radius) * 100);
		clearSwatchSelection();
		changeColor(hue, saturation, hsb[colorPosition][2]);
	}

	wheel.addEventListener("pointerdown", function(event) {
		wheel.setPointerCapture(event.pointerId);
		pickFromWheel(event);
	});
	wheel.addEventListener("pointermove", function(event) {
		if (wheel.hasPointerCapture(event.pointerId)) pickFromWheel(event);
	});
	wheel.addEventListener("keydown", function(event) {
		// Left/right turn the hue, up/down change the saturation.
		const steps = { ArrowLeft: [-5, 0], ArrowRight: [5, 0], ArrowDown: [0, -5], ArrowUp: [0, 5] }[event.key];
		if (!steps) return;
		event.preventDefault();
		const [hue, saturation, value] = hsb[colorPosition];
		changeColor((hue + steps[0] + 360) % 360, Math.max(0, Math.min(100, saturation + steps[1])), value);
	});

	document.getElementById("color-val").addEventListener("input", function(event) {
		clearSwatchSelection();
		changeColor(hsb[colorPosition][0], hsb[colorPosition][1], Number(event.target.value));
	});

	const kelvinInput = document.getElementById("color-kelvin");
	const kelvinStops = [];
	for (let kelvin = Number(kelvinInput.min); kelvin <= Number(kelvinInput.max); kelvin += 1300) {
		kelvinStops.push(kelvinToHex(kelvin));
	}
	kelvinInput.style.setProperty("--track", `linear-gradient(90deg, ${kelvinStops.join(", ")})`);
	kelvinInput.addEventListener("input", function() {
		const kelvin = Number(kelvinInput.value);
		document.getElementById("color-kelvin-value").textContent = kelvin;
		const [hue, saturation] = hexToHsv(kelvinToHex(kelvin));
		clearSwatchSelection();
		changeColor(hue, saturation, hsb[colorPosition][2]);
	});

	document.getElementById("swatch-grid").addEventListener("click", function(event) {
		const swatch = event.target.closest(".swatch");
		if (!swatch) return;
		clearSwatchSelection();
		swatch.classList.add("selected");
		changeColor(...hexToHsv(swatch.dataset.color));
	});

	document.getElementById("color-off").addEventListener("click", function() {
		clearSwatchSelection();
		changeColor(hsb[colorPosition][0], hsb[colorPosition][1], 0);
	});

	document.getElementById("color-form").addEventListener("submit", event => event.preventDefault());

	const connHost = document.getElementById("conn-host");
	if (connHost) connHost.textContent = location.hostname;

	document.querySelectorAll(".status-button").forEach(btn => {
		btn.addEventListener("click", function() {
			let value = this.value;
			const statusEl = document.getElementById("status");
			if (statusEl) statusEl.value = translate("settings.status.connecting");

			if (value === "1") {
				value = 0;
				document.querySelectorAll(".status-button").forEach(btn => { btn.value = value; });
				if (websocket) websocket.close();
			} else {
				value = 1;
				document.querySelectorAll(".status-button").forEach(btn => { btn.value = value; });
				initWebsocket();
			}
		});
	});

	const menu = document.getElementById("menu");
	const menuLinks = document.querySelectorAll(".nav-link[data-navigation]");
	const navMore = document.getElementById("nav-more");

	function setMoreOpen(open) {
		menu.classList.toggle("more-open", open);
		navMore.setAttribute("aria-expanded", open);
	}

	navMore.addEventListener("click", () => setMoreOpen(!menu.classList.contains("more-open")));
	document.addEventListener("click", function(event) {
		if (!menu.contains(event.target)) setMoreOpen(false);
	});
	menu.addEventListener("keydown", function(event) {
		if (event.key === "Escape") setMoreOpen(false);
	});

	function setActiveNavigation(navigation) {
		let activeInMore = false;
		menuLinks.forEach(elem => {
			const isActive = elem.dataset.navigation === navigation;
			elem.classList.toggle("active", isActive);
			elem.toggleAttribute("aria-current", isActive);
			if (isActive) {
				elem.setAttribute("aria-current", "page");
				activeInMore = elem.parentElement.id === "menu-more";
				setI18nText(document.getElementById("page-title"), elem.dataset.title || elem.querySelector("span").dataset.i18next);
			}
		});
		navMore.classList.toggle("active", activeInMore);
		document.getElementById("page-sub").hidden = navigation !== "main";
	}

	/**
	 * A menu item has been clicked.
	 */
	document.querySelectorAll("a[data-navigation]").forEach(navLink => {
		navLink.addEventListener("click", function(event) {
			event.preventDefault();
			let navigation = this.dataset.navigation;

			setActiveNavigation(navigation);
			setMoreOpen(false);

			if (navigation === "functions") {
				sendCmd(CMD.REQ_BIRTHDAYS);
				sendCmd(CMD.REQ_SYMBOLS);
				setElementsForFunctionsMenu();
				showCategoryOfSelectedMode();
			}
			if (navigation === "smart-home") {
				sendCmd(CMD.REQ_MQTT_VALUES);
			}
			if (navigation === "frontoptions") {
				sendCmd(CMD.REQ_CONFIG_VALUES);
			}
			if (navigation === "main" || navigation === "settings" || navigation === "frontoptions") {
				sendCmd(CMD.REQ_CONFIG_VALUES);
				sendCmd(CMD.REQ_AUTO_BRIGHT);
				updateManualTimeInput();
				autoBrightUpdater();
			} else {
				autoBrightStop();
			}

			// show/hide sections
			document.querySelectorAll(".section").forEach(sec => {
				sec.hidden = !sec.classList.contains(`section-${navigation}`);
			});
			window.scrollTo(0, 0);
		});
	});

	setActiveNavigation("main");

	document.querySelectorAll("input[name='mode-category']").forEach(input => {
		input.addEventListener("change", () => showModeCategory(input.value));
	});

	/**
	 * The clock mode has been changed.
	 */
	document.querySelectorAll("input[name='mode']").forEach(input => {
		input.addEventListener("change", function(event) {
			let id = event.target.id;
			let selected = MODE_CONTROL_STATE[id];
			if (selected) {
				command = selected.cmd;
				setElementsForFunctionsMenu();
				showCategoryOfSelectedMode();

				sendColorData(command);
				setSliders();
				setColors();
			}
		});
	});

	let sliderTimeout = null;

	document.querySelectorAll("[id*='slider']").forEach(slider => {
		slider.addEventListener("input", function(event) {
			if (sliderTimeout) return;

			let id = event.target.id;
			if (id === "slider-brightness") {
				effectBri = event.target.value;
				sendBrightnessData(false);
			}
			if (id === "slider-speed") {
				effectSpeed = event.target.value;
				sendSpeedData(false);
			}
			if (id === "slider-fire-cooling" || id === "slider-fire-sparking") {
				fireCooling = document.getElementById("slider-fire-cooling").value;
				fireSparking = document.getElementById("slider-fire-sparking").value;
				sendFireData(false);
			}
			setSliders();

			sliderTimeout = setTimeout(function() {
				sliderTimeout = null;
			}, 20);
		});
	});

	const speedSlider = document.getElementById("slider-speed");
	if (speedSlider) {
		speedSlider.addEventListener("change", function() {
			effectSpeed = speedSlider.value;
			setSliders();
			sendSpeedData(true);
		});
	}

	["slider-fire-cooling", "slider-fire-sparking"].forEach(id => {
		const slider = document.getElementById(id);
		if (!slider) return;
		slider.addEventListener("change", function() {
			fireCooling = document.getElementById("slider-fire-cooling").value;
			fireSparking = document.getElementById("slider-fire-sparking").value;
			setSliders();
			sendFireData(true);
		});
	});

	document.querySelectorAll("[id^='colorize-']").forEach(el => {
		el.addEventListener("change", function() {
			colorize = document.getElementById("colorize-mode").value;

			applyColorizeMode();
			sendCmd(CMD.SET_COLORIZE, nstr(colorize));
			debugMessage(`Colorize${debugMessageReconfigured}`);
		});
	});

	["transition-types", "transition-duration", "transition-demo"].forEach(id => {
		document.getElementById(id).addEventListener("change", function() {
			transitionType = document.getElementById("transition-types").value;
			transitionDuration = document.getElementById("transition-duration").value;
			transitionDemo = document.getElementById("transition-demo").checked;

			sendCmd(CMD.MODE_TRANSITION, nstr(transitionType) + nstr(transitionDuration) + nstr(transitionDemo ? 1 : 0));
			debugMessage(`Transition${debugMessageReconfigured}`);
			setElementsForFunctionsMenu();
		});
	});

	const initValsBtn = document.getElementById("initial-values-button");
	if (initValsBtn) {
		initValsBtn.addEventListener("click", () => sendColorData(CMD.SET_INITIAL_VALUES));
	}

	const wifiBtn = document.getElementById("wifi-button");
	if (wifiBtn) {
		wifiBtn.addEventListener("click", function() {
			sendCmd(CMD.SET_WIFI_AND_RESTART);
			debugMessage(`WiFi${debugMessageReconfigured}`);
		});
	}

	["auto-bright-min", "auto-bright-max", "auto-bright-peak"].forEach(id => {
		document.getElementById(id).addEventListener("input", updateAutoBrightValues);
	});

	document.querySelectorAll("[id*='auto-bright']").forEach(el => {
		el.addEventListener("change", function(event) {
			autoBrightEnabled = document.getElementById("auto-bright-enabled").value;
			autoBrightMin = document.getElementById("auto-bright-min").value;
			autoBrightMax = document.getElementById("auto-bright-max").value;

			if (parseInt(autoBrightMin) > parseInt(autoBrightMax)) {
				autoBrightMax = autoBrightMin;
				document.getElementById("auto-bright-max").value = autoBrightMax;
			}

			autoBrightPeak = document.getElementById("auto-bright-peak").value;
			sendCmd(CMD.SET_AUTO_BRIGHT, nstr(autoBrightEnabled) + nstr(autoBrightMin) + nstr(autoBrightMax) + nstr4(autoBrightPeak));
			sendCmd(CMD.REQ_AUTO_BRIGHT);

			autoBrightDisplay = Number(document.getElementById("auto-bright-enabled").value);
			enableSpecific("specific-layout-brightness-man", !autoBrightDisplay);
			enableSpecific("specific-layout-brightness-auto", autoBrightDisplay);
		});
	});

	const timeServerBtn = document.getElementById("timeserver-button");
	if (timeServerBtn) {
		timeServerBtn.addEventListener("click", function() {
			sendCmd(CMD.SET_TIMESERVER, getPaddedTextField(document.getElementById("timeserver").value));
			debugMessage(`Timeserver${debugMessageReconfigured}`);
		});
	}

	const timezoneBtn = document.getElementById("timezone-button");
	if (timezoneBtn) {
		timezoneBtn.addEventListener("click", function() {
			sendCmd(CMD.SET_TIMEZONE, getPaddedTextField(document.getElementById("timezone").value));
			sendCmd(CMD.REQ_CONFIG_VALUES);
			debugMessage(`Timezone${debugMessageReconfigured}`);
		});
	}

	const scrollTextBtn = document.getElementById("scrollingtext-button");
	if (scrollTextBtn) {
		scrollTextBtn.addEventListener("click", function() {
			sendCmd(CMD.SET_SCROLLINGTEXT, getPaddedTextField(document.getElementById("scrollingtext").value));
			debugMessage(`ScrollingText${debugMessageReconfigured}`);
		});
	}

	const functionsSettingsForm = document.getElementById("functions-settings-form");
	if (functionsSettingsForm) {
		functionsSettingsForm.addEventListener("submit", function(event) {
			event.preventDefault();
		});
	}

	document.querySelectorAll("[id*='brightness']").forEach(el => {
		el.addEventListener("change", () => sendBrightnessData(true));
	});

	const weatherBtn = document.getElementById("weather-button");
	if (weatherBtn) {
		weatherBtn.addEventListener("click", function() {
			sendCmd(CMD.SET_WEATHER_DATA, document.getElementById("owm-city-id").value + " " + document.getElementById("owm-api-key").value);
			debugMessage(`OpenWeatherMap Login${debugMessageReconfigured}`);
		});
	}

	const showMinsBtn = document.getElementById("show-minutes");
	if (showMinsBtn) {
		showMinsBtn.addEventListener("change", function() {
			sendCmd(CMD.SET_MINUTE, nstr(this.value));
			debugMessage(`MinuteVariant${debugMessageReconfigured}`);
		});
	}

	const showSecsBtn = document.getElementById("show-seconds");
	if (showSecsBtn) {
		showSecsBtn.addEventListener("change", function() {
			sendCmd(CMD.SET_SETTING_SECOND, nstr(this.value));
			debugMessage(`SecondVariant${debugMessageReconfigured}`);
		});
	}

	const frontLayoutBtn = document.getElementById("front-layout");
	if (frontLayoutBtn) {
		frontLayoutBtn.addEventListener("change", function() {
			sendCmd(CMD.SET_CLOCK_TYPE, nstr(this.value));
			sendCmd(CMD.REQ_CONFIG_VALUES);
			debugMessage(`FrontLayout${debugMessageReconfigured}`);
		});
	}

	const secondsFrameLedCountInput = document.getElementById("seconds-frame-led-count");
	if (secondsFrameLedCountInput) {
		secondsFrameLedCountInput.addEventListener("change", function() {
			if (!this.reportValidity()) {
				return;
			}
			sendCmd(CMD.SET_SECONDS_FRAME, nstr(this.value));
			sendCmd(CMD.REQ_CONFIG_VALUES);
			debugMessage(`SecondsFrameLedCount${debugMessageReconfigured}`);
		});
	}

	const colorTypeBtn = document.getElementById("colortype-button");
	if (colorTypeBtn) {
		colorTypeBtn.addEventListener("click", function() {
			sendCmd(CMD.SET_COLORTYPE, nstr(document.getElementById("colortype").value));
			debugMessage(`Colortype${debugMessageReconfigured}`);
		});
	}

	const hardwarePinsBtn = document.getElementById("hardware-pins-button");
	if (hardwarePinsBtn) {
		hardwarePinsBtn.addEventListener("click", function() {
			const pinInputs = [
				document.getElementById("led-pin"),
				document.getElementById("power-button-pin"),
				document.getElementById("mode-button-pin"),
				document.getElementById("speed-button-pin"),
				document.getElementById("i2c-sda-pin"),
				document.getElementById("i2c-scl-pin")
			];

			pinInputs.forEach(input => {
				input.setCustomValidity("");
			});
			if (pinInputs.some(input => !input.reportValidity())) {
				return;
			}

			const pins = pinInputs.map(input => input.value);
			const i2cPins = pins.slice(4);
			const hasIncompleteI2cPins = i2cPins.includes("255") && !i2cPins.every(pin => pin === "255");
			if (hasIncompleteI2cPins) {
				pinInputs[4].setCustomValidity(i18next.t("settings.hardware-pins.i2c-pair"));
				pinInputs[4].reportValidity();
				return;
			}

			const assignedPins = pins.filter(pin => pin !== "255");
			const hasDuplicate = new Set(assignedPins).size !== assignedPins.length;
			if (hasDuplicate) {
				pinInputs.forEach(input => {
					input.setCustomValidity(i18next.t("settings.hardware-pins.duplicate"));
				});
				pinInputs[0].reportValidity();
				return;
			}

			sendCmd(CMD.SET_HARDWARE_PINS, pins.map(nstr).join(""));
			sendCmd(CMD.REQ_CONFIG_VALUES);
			showRebootRecommendedBanner();
			debugMessage(`Hardware pins${debugMessageReconfigured}`);
		});
	}

	const i2cScanBtn = document.getElementById("i2c-scan-button");
	if (i2cScanBtn) {
		i2cScanBtn.addEventListener("click", function() {
			const i2cInputs = [
				document.getElementById("i2c-sda-pin"),
				document.getElementById("i2c-scl-pin")
			];
			const result = document.getElementById("i2c-scan-result");

			i2cInputs.forEach(input => {
				input.setCustomValidity("");
			});
			if (i2cInputs.some(input => !input.reportValidity())) {
				return;
			}

			const pins = i2cInputs.map(input => input.value);
			const hasIncompleteI2cPins = pins.includes("255") && !pins.every(pin => pin === "255");
			if (hasIncompleteI2cPins) {
				i2cInputs[0].setCustomValidity(i18next.t("settings.hardware-pins.i2c-pair"));
				i2cInputs[0].reportValidity();
				return;
			}

			if (result) {
				result.value = i18next.t("settings.hardware-pins.i2c-scanning");
			}
			sendCmd(CMD.REQ_I2C_SCAN, pins.map(nstr).join(""));
			debugMessage("I2C scan requested");
		});
	}

	const symbolForm = document.getElementById("symbol-form");
	if (symbolForm) {
		symbolForm.addEventListener("change", function(event) {
			if (event.target.name !== "symbol-choice") return;
			symbolEditorOpenRequested = true;
			sendCmd(CMD.SET_SYMBOL, `:${event.target.value}`);
			window.setTimeout(() => sendCmd(CMD.REQ_SYMBOLS), 100);
			debugMessage(`Symbol${debugMessageReconfigured}`);
		});
	}

	const symbolNew = document.getElementById("symbol-new");
	if (symbolNew) {
		symbolNew.addEventListener("click", function() {
			const name = window.prompt("Name des neuen Symbols (Buchstaben, Zahlen, - oder _):");
			if (name === null) return;
			if (!/^[A-Za-z0-9_-]{1,24}$/.test(name) ||
				[...BUILTIN_SYMBOLS, ...loadedCustomSymbols].some(existing => existing.toLowerCase() === name.toLowerCase())) {
				window.alert("Bitte einen gültigen, noch nicht verwendeten Namen eingeben.");
				return;
			}
			showSymbolEditor(name, currentLayoutRows, currentLayoutCols, []);
			setCustomSymbols([...loadedCustomSymbols, name], name, loadedSymbolPreviews);
		});
	}

	const symbolSave = document.getElementById("symbol-save");
	if (symbolSave) symbolSave.addEventListener("click", () => sendSymbolEdit(false));
	const symbolClear = document.getElementById("symbol-clear");
	if (symbolClear) {
		symbolClear.addEventListener("click", () => {
			document.querySelectorAll("#symbol-matrix .symbol-pixel").forEach(pixel =>
				pixel.setAttribute("aria-pressed", "false"));
		});
	}
	const symbolReset = document.getElementById("symbol-reset");
	if (symbolReset) symbolReset.addEventListener("click", () => sendSymbolEdit(true));

	const hostNameBtn = document.getElementById("hostname-button");
	if (hostNameBtn) {
		hostNameBtn.addEventListener("click", function() {
			sendCmd(CMD.SET_HOSTNAME, getPaddedTextField(document.getElementById("hostname").value));
			debugMessage(`Hostname${debugMessageReconfigured}`);
		});
	}

	document.querySelectorAll("[id*='boot-show']").forEach(el => {
		el.addEventListener("change", function() {
			let blink = document.getElementById("boot-show-led-blink").checked ? 1 : 0;
			let sweep = document.getElementById("boot-show-led-sweep").checked ? 1 : 0;
			let wifi = document.getElementById("boot-show-wifi").checked ? 1 : 0;
			let ip = document.getElementById("boot-show-ip").checked ? 1 : 0;

			sendCmd(CMD.SET_BOOT, nstr(blink) + nstr(sweep) + nstr(wifi) + nstr(ip));
			debugMessage(`Bootoption${debugMessageReconfigured}`);
		});
	});

	const telnetSwitch = document.getElementById("telnet-enabled");
	if (telnetSwitch) {
		telnetSwitch.addEventListener("change", function() {
			sendCmd(CMD.SET_TELNET, nstr(telnetSwitch.checked ? 1 : 0));
			debugMessage(`Telnet${debugMessageReconfigured}`);
		});
	}

	const disableBtn = document.getElementById("disable-button");
	if (disableBtn) disableBtn.addEventListener("click", () => sendCmd(CMD.SET_WIFI_DISABLED));

	const resetBtn = document.getElementById("reset-button");
	if (resetBtn) resetBtn.addEventListener("click", () => sendCmd(CMD.RESET));

	const rebootRecommendedBtn = document.getElementById("reboot-recommended-button");
	if (rebootRecommendedBtn) {
		rebootRecommendedBtn.addEventListener("click", function() {
			hideRebootRecommendedBanner();
			sendCmd(CMD.RESET);
		});
	}

	document.querySelectorAll(".birthdays input").forEach(input => {
		input.addEventListener("input", function(event) {
			let val = event.target.value.replace(/\D/g, "");
			if (val.length > 2) {
				val = val.substring(0, 2) + "-" + val.substring(2, 4);
			}
			event.target.value = val;
		});
	});

	const bdaysStoreBtn = document.getElementById("birthdays-store-button");
	if (bdaysStoreBtn) {
		bdaysStoreBtn.addEventListener("click", function() {
			let payload = "";
			for (let i = 0; i < 5; i++) {
				payload += getPaddedString(document.getElementById(`birthdays-date${i}`).value, 5);
			}
			sendCmd(CMD.SET_BIRTHDAYS, payload);
		});
	}

	const uhrzeitBtn = document.getElementById("uhrzeit-button");
	if (uhrzeitBtn) {
		uhrzeitBtn.addEventListener("click", function() {
			const timeEl = document.getElementById("time");
			if (!timeEl.validity.valid) return;

			const timeString = timeEl.value;
			const [hours, minutes] = timeString.split(":");

			sendCmd(CMD.SET_TIME_MANUAL, nstr(hours) + nstr(minutes));
			debugMessage(`Time manually set to ${hours}:${minutes}`);
		});
	}

	const mqttBtn = document.getElementById("mqtt-button");
	if (mqttBtn) {
		mqttBtn.addEventListener("click", function() {
			const state = document.getElementById("mqtt-state").checked ? 1 : 0;
			const port = document.getElementById("mqtt-port").value;
			const server = document.getElementById("mqtt-server").value;
			const user = document.getElementById("mqtt-user").value;
			const pass = document.getElementById("mqtt-pass").value;
			const clientId = document.getElementById("mqtt-clientid").value;
			const topic = document.getElementById("mqtt-topic").value;

			const payload = nstr(state) +
							nstr5(port) +
							getPaddedTextField(server) +
							getPaddedTextField(user) +
							getPaddedTextField(pass) +
							getPaddedTextField(clientId) +
							getPaddedTextField(topic);

			sendCmd(CMD.SET_MQTT, payload);
			debugMessage(`MQTT config${debugMessageReconfigured}`);
		});
	}

	const mqttDiscBtn = document.getElementById("mqtt-discovery-button");
	if (mqttDiscBtn) {
		mqttDiscBtn.addEventListener("click", function() {
			sendCmd(CMD.SET_MQTT_HA_DISCOVERY);
			debugMessage(`MQTT Discovery${debugMessageReconfigured}`);
		});
	}

	document.querySelectorAll("[id*='it-is-variant']").forEach(el => {
		el.addEventListener("change", function() {
			let payload = "";
			itIsVar = document.getElementById(`it-is-variant`).value;
			payload += nstr(itIsVar);
			sendCmd(CMD.SET_IT_IS_VARIANT, payload);
			debugMessage(`itIsVar${debugMessageReconfigured}`);
		});
	});

	document.querySelectorAll("[id*='langvar']").forEach(el => {
		el.addEventListener("change", function() {
			let payload = "";
			for (let i = 0; i < 5; i++) {
				langVar[i] = document.getElementById(`langvar-${i}`).value;
				payload += nstr(langVar[i]);
			}
			sendCmd(CMD.SET_LANGUAGE_VARIANT, payload);
			debugMessage(`langVar${debugMessageReconfigured}`);
		});
	});

	document.querySelectorAll("[id*='layvar']").forEach(el => {
		el.addEventListener("change", function() {
			let payload = "";
			for (let i = 0; i < 6; i++) {
				layVar[i] = document.getElementById(`layvar-${i}`).checked ? 1 : 0;
				payload += nstr(layVar[i]);
			}
			sendCmd(CMD.SET_LAYOUT_VARIANT, payload);
			debugMessage(`layVar${debugMessageReconfigured}`);
		});
	});

	document.querySelectorAll("[id*='buildtype']").forEach(el => {
		el.addEventListener("change", function(event) {
			sendCmd(CMD.SET_BUILDTYPE, nstr(event.target.value));
			showRebootRecommendedBanner();
			debugMessage(`buildtype${debugMessageReconfigured}`);
		});
	});

	document.querySelectorAll("[id*='whitetype']").forEach(el => {
		el.addEventListener("change", function(event) {
			sendCmd(CMD.SET_WHITETYPE, nstr(event.target.value));
			debugMessage(`whitetype${debugMessageReconfigured}`);
		});
	});
});
