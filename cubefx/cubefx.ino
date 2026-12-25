// CubeFX by Cp0204: https://github.com/Cp0204/CubeFX
// Modified by TrousersRippin in December 2026. See README.md for the changes.

#define VERSION "v0.1.4"

#include <ArduinoJson.h>
#include <EEPROM.h>
#include <OneButton.h>          // https://github.com/mathertel/OneButton
#include <WS2812FX.h>           // https://github.com/kitesurfer1404/WS2812FX
#include <ESPAsyncWebServer.h>  // https://github.com/me-no-dev/ESPAsyncWebServer
#include <WiFi.h>
#include <ESPmDNS.h>
#include <Update.h>

/* Put your HOST SSID & Password */
const char *hostname = "CubeFX";
const char *ssid = "ZimaCube";       // Enter SSID here
// To use your own AP password, create cubefx/secrets.h (git-ignored) containing:
//   #define AP_PASSWORD "your-password"
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef AP_PASSWORD
#define AP_PASSWORD "homecloud"
#endif
static_assert(sizeof(AP_PASSWORD) >= 9 && sizeof(AP_PASSWORD) <= 64, "AP_PASSWORD must be 8-63 characters");
const char *password = AP_PASSWORD;

/* Put IP Address details */
IPAddress local_ip(172, 16, 1, 1);
IPAddress gateway(172, 16, 1, 1);
IPAddress subnet(255, 255, 255, 0);

/* Put HTTP details */
const uint8_t http_port = 80;

AsyncWebServer httpServer(http_port);

static const char htmlPanel[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CubeFX</title>
<style>
:root{color-scheme:light dark;--bg:#eef0f3;--card:#fff;--text:#1b1f24;--dim:#5b6470;--line:#d5dae0;--accent:#2563c9;--bad:#b3261e}
@media(prefers-color-scheme:dark){:root{--bg:#14171b;--card:#1f242a;--text:#eceff2;--dim:#a3adb8;--line:#38404a;--accent:#7fb0ff;--bad:#ff9d94}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:18px/1.5 system-ui,sans-serif}
main{max-width:540px;margin:0 auto;padding:20px 16px 40px}
header{display:flex;align-items:center;justify-content:space-between;margin-bottom:16px}
h1{font-size:28px;margin:0}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:18px;margin:0 0 16px;min-width:0}
.field{margin-bottom:20px}
.field:last-child{margin-bottom:0}
label,.label{display:flex;justify-content:space-between;font-weight:600;margin-bottom:6px}
output{color:var(--dim);font-weight:400}
select,button,.button{font:inherit;color:inherit;width:100%;min-height:50px;padding:10px 14px;border:1px solid var(--line);border-radius:8px;background:var(--bg)}
button,.button{display:block;text-align:center;text-decoration:none;font-weight:600;cursor:pointer}
select{appearance:none;-webkit-appearance:none;padding-right:40px;background:linear-gradient(45deg,transparent 50%,var(--dim) 50%) right 21px center/7px 7px no-repeat,linear-gradient(-45deg,transparent 50%,var(--dim) 50%) right 14px center/7px 7px no-repeat,var(--bg)}
.row{display:flex;gap:12px}
input[type=range]{width:100%;height:36px;margin:0;accent-color:var(--accent)}
.switch{justify-content:flex-start;align-items:center;gap:10px;margin:0;cursor:pointer}
.switch input{width:28px;height:28px;margin:0;accent-color:var(--accent)}
#colors{display:grid;grid-template-columns:repeat(auto-fill,minmax(56px,1fr));gap:10px}
#colors input{width:100%;height:50px;padding:3px;border:1px solid var(--line);border-radius:8px;background:var(--bg);cursor:pointer}
#same{margin-top:12px}
#status{min-height:27px;margin:0 0 12px;color:var(--dim)}
#status.bad{color:var(--bad)}
.danger{color:var(--bad)}
:focus-visible{outline:3px solid var(--accent);outline-offset:2px}
fieldset:disabled{opacity:.5}
[hidden]{display:none!important}
</style>
</head>
<body>
<main>
<header><h1>CubeFX</h1></header>
<p id="status" role="status">Loading...</p>
<button type="button" id="retry" class="card" hidden>Try again</button>
<fieldset id="controls" class="card" disabled>
<div class="field"><label class="switch"><input type="checkbox" id="on">Lights on</label></div>
<div class="field"><label for="effect">Effect</label><select id="effect"></select></div>
<div class="field row"><button type="button" id="next">Next effect</button><button type="button" id="random">Random</button></div>
<div class="field"><label for="lightness">Brightness<output id="lightnessOut"></output></label><input type="range" id="lightness" min="0" max="255"></div>
<div class="field"><label for="speed">Speed<output id="speedOut"></output></label><input type="range" id="speed" min="0" max="255"></div>
<div class="field"><div class="label" id="colorLabel">Colour</div><div id="colors"></div><button type="button" id="same">Use the first colour for all</button></div>
</fieldset>
<div class="row"><a class="button" href="/update">Update firmware</a><button type="button" id="wifi" class="danger">Turn off WiFi</button></div>
</main>
<script>
const $ = id => document.getElementById(id);
const LEDS = 13;
const names = 'Blink|Breath|Color Wipe|Color Wipe Inverse|Color Wipe Reverse|Color Wipe Reverse Inverse|Color Wipe Random|Random Color|Single Dynamic|Multi Dynamic|Rainbow|Rainbow Cycle|Scan|Dual Scan|Fade|Theater Chase|Theater Chase Rainbow|Running Lights|Twinkle|Twinkle Random|Twinkle Fade|Twinkle Fade Random|Sparkle|Flash Sparkle|Hyper Sparkle|Strobe|Strobe Rainbow|Multi Strobe|Blink Rainbow|Chase White|Chase Color|Chase Random|Chase Rainbow|Chase Flash|Chase Flash Random|Chase Rainbow White|Chase Blackout|Chase Blackout Rainbow|Color Sweep Random|Running Color|Running Red Blue|Running Random|Larson Scanner|Comet|Fireworks|Fireworks Random|Merry Christmas|Fire Flicker|Fire Flicker (soft)|Fire Flicker (intense)|Circus Combustus|Halloween|Bicolor Chase|Tricolor Chase|TwinkleFOX|Rain|Block Dissolve|ICU|Dual Larson|Running Random2|Filler Up|Rainbow Larson|Rainbow Fireworks|Trifade|VU Meter|Heartbeat|Bits|Multi Comet|Flipbook|Popcorn|Oscillator'.split('|');
const effects = [[5, 'My colours (each LED)'], [2, 'Static'], [1, 'Breath'], [3, 'Water Drop'], [4, 'Starry Sky']];
names.forEach((name, i) => { if (i !== 1) effects.push([-(i + 1), name]); });
effects.push([0, 'Step to the next effect']);
effects.forEach(([id, name]) => $('effect').add(new Option(name, id)));
const pickers = [];
for (let i = 0; i < LEDS; i++) {
  const p = document.createElement('input');
  p.type = 'color';
  p.setAttribute('aria-label', 'Colour ' + (i + 1));
  p.addEventListener('change', queueSend);
  $('colors').append(p);
  pickers.push(p);
}
let timer, sending = false, again = false, wifiOff = false;

function status(text, bad) {
  $('status').textContent = text;
  $('status').classList.toggle('bad', !!bad);
}
function refresh() {
  const each = $('effect').value === '5';
  pickers.forEach((p, i) => { p.hidden = i > 0 && !each; });
  $('same').hidden = !each;
  $('colorLabel').textContent = each ? 'Colours' : 'Colour (some effects choose their own)';
  for (const id of ['lightness', 'speed']) $(id + 'Out').textContent = Math.round($(id).value / 2.55) + '%';
}
function show(s) {
  $('on').checked = s.on === 1;
  $('effect').value = s.id === -2 ? 1 : s.id;
  $('speed').value = s.speed;
  $('lightness').value = s.lightness;
  s.data.forEach((c, i) => { if (pickers[i]) pickers[i].value = '#' + c; });
  refresh();
}
async function call(path, options) {
  const res = await fetch(path, { cache: 'no-store', signal: AbortSignal.timeout(8000), ...options });
  if (!res.ok) throw new Error('error ' + res.status);
  return res.json();
}
async function load(path) {
  $('retry').hidden = true;
  try {
    show(await call(path));
    $('controls').disabled = false;
    status(path === '/get' ? 'Connected. Changes apply straight away.' : 'Random effect applied.');
  } catch (e) {
    status('Could not reach the board. Check you are on its WiFi.', true);
    $('retry').hidden = false;
  }
}
function queueSend() {
  refresh();
  clearTimeout(timer);
  timer = setTimeout(send, 250);
}
async function send() {
  if (wifiOff) return;
  if (sending) { again = true; return; }
  sending = true;
  try {
    await call('/post', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({
      on: $('on').checked ? 1 : 0, id: +$('effect').value, speed: +$('speed').value, lightness: +$('lightness').value,
      data: pickers.map(p => p.value.slice(1))
    }) });
    status('Applied.');
  } catch (e) {
    status('That change was not confirmed. Check the WiFi and try again.', true);
  }
  sending = false;
  if (again) { again = false; send(); }
}
for (const id of ['on', 'effect', 'speed', 'lightness']) $(id).addEventListener('change', queueSend);
for (const id of ['speed', 'lightness']) $(id).addEventListener('input', refresh);
$('next').addEventListener('click', () => {
  const s = $('effect');
  s.selectedIndex = (s.selectedIndex + 1) % (s.length - 1);
  queueSend();
});
$('random').addEventListener('click', () => { clearTimeout(timer); load('/light/random'); });
$('retry').addEventListener('click', () => load('/get'));
$('same').addEventListener('click', () => { pickers.forEach(p => { p.value = pickers[0].value; }); queueSend(); });
$('wifi').addEventListener('click', async () => {
  if (!confirm('Turn off the CubeFX WiFi?\n\nIt stays off after a restart. To turn it back on, hold the BOOT button for 3 seconds and release.')) return;
  clearTimeout(timer);
  try {
    await call('/wifi/off');
    wifiOff = true;
    $('controls').disabled = $('wifi').disabled = true;
    status('WiFi is turning off. Hold BOOT for 3 seconds and release to turn it back on.');
  } catch (e) {
    status('Could not confirm that the WiFi turned off. Check whether it is still visible.', true);
  }
});
load('/get');
</script>
</body>
</html>)HTML";

static const char htmlUpdate[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CubeFX update</title>
<style>
:root{color-scheme:light dark;--bg:#eef0f3;--card:#fff;--text:#1b1f24;--dim:#5b6470;--line:#d5dae0;--accent:#2563c9}
@media(prefers-color-scheme:dark){:root{--bg:#14171b;--card:#1f242a;--text:#eceff2;--dim:#a3adb8;--line:#38404a;--accent:#7fb0ff}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:18px/1.5 system-ui,sans-serif}
main{max-width:540px;margin:0 auto;padding:20px 16px 40px}
h1{font-size:28px;margin:0 0 16px}
form{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:18px}
label{font-weight:600}
input,button{font:inherit;width:100%;margin:8px 0 16px}
button{min-height:50px;margin:0;font-weight:600;color:inherit;background:var(--bg);border:1px solid var(--line);border-radius:8px;cursor:pointer}
a{color:var(--accent)}
:focus-visible{outline:3px solid var(--accent);outline-offset:2px}
</style>
</head>
<body>
<main>
<h1>Update firmware</h1>
<form id="form"><label for="file">Firmware file (the OTA .bin)</label><input type="file" id="file" name="firmware" accept=".bin" required><button id="go">Update</button></form>
<p id="status" role="status">Installed version: )HTML" VERSION R"HTML(</p>
<p><a href="/">Back to the lights</a></p>
</main>
<script>
const $ = id => document.getElementById(id);
$('form').addEventListener('submit', async event => {
  event.preventDefault();
  const body = new FormData($('form'));
  $('go').disabled = true;
  $('status').textContent = 'Uploading. Keep this page open and the power on.';
  try {
    const text = await (await fetch('/update', { method: 'POST', body })).text();
    $('status').textContent = text.includes('SUCCESS') ? 'Updated. The board is restarting; reconnect to its WiFi if needed.' : 'The update failed. The installed firmware was not replaced.';
  } catch (e) {
    $('status').textContent = 'The connection dropped. The board may be restarting. Reconnect, reload this page and check the version.';
  }
  $('go').disabled = false;
});
</script>
</body>
</html>)HTML";

// WS2812 设置
#define LED_PIN 2
#define NUM_PIXELS 13
WS2812FX ws2812fx = WS2812FX(NUM_PIXELS, LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip = Adafruit_NeoPixel(NUM_PIXELS, LED_PIN, NEO_GRB + NEO_KHZ800);  // Just used to calculate compatible colors

// 板载LED
#define BOARD_LED 8

// 按键设置
#define BTN_PIN 9
#define BTN_LONG_PRESS_MS 3000  // Hold this long, then release, to turn the AP back on
#define AP_IDLE_OFF_MS (10UL * 60 * 1000)  // After a BOOT hold, turn the AP off once nobody has been connected this long
#define AP_CLOSE_DELAY_MS 1000  // Time for the /wifi/off reply to reach the client
#define MAX_POST_BYTES 4096
OneButton button(BTN_PIN, true);

// 默认参数
bool isLightOn = true;
int8_t effectId = 5;
uint8_t effectSpeed = 128;
uint8_t lightness = 255;
uint32_t colors[NUM_PIXELS] = {
  0xFF0000,  // 红色
  0xFF8000,  // 橙色
  0xFFFF00,  // 黄色
  0x80FF00,  // 黄绿色
  0x00FF00,  // 绿色
  0x00FF80,  // 青绿色
  0x00FFFF,  // 青色
  0x0080FF,  // 蓝绿色
  0x0000FF,  // 蓝色
  0x8000FF,  // 紫色
  0xFF00FF,  // 粉红色
  0xFF0080,  // 玫瑰红色
  0xFF0000   // 红色
};

// Web handlers run in another task. They only touch requestedState, and loop() applies it to the variables above.
struct LightState {
  bool on;
  int8_t id;
  uint8_t speed;
  uint8_t lightness;
  uint32_t colors[NUM_PIXELS];
};
enum LightChange : uint8_t { CHANGE_NONE, CHANGE_SWITCH, CHANGE_EFFECT };
LightState requestedState;
LightChange requestedChange = CHANGE_NONE;
portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;
SemaphoreHandle_t eepromMutex = xSemaphoreCreateMutex();

// EEPROM 操作
#define EEPROM_ADDR_IS_LIGHT_ON 0
#define EEPROM_ADDR_EFFECT_ID 1
#define EEPROM_ADDR_EFFECT_SPEED 2
#define EEPROM_ADDR_LIGHTNESS 3
#define EEPROM_ADDR_COLORS 4
// Added after the original layout, so settings saved by older versions still load
#define EEPROM_ADDR_AP_STATE (EEPROM_ADDR_COLORS + NUM_PIXELS * sizeof(uint32_t))
#define EEPROM_ADDR_INIT_MARK (EEPROM_ADDR_AP_STATE + 1)
#define EEPROM_SIZE (EEPROM_ADDR_INIT_MARK + 1)
#define AP_STATE_ON 0x01
#define AP_STATE_TEMP 0x5A  // On after a BOOT hold, turns itself off when idle
#define AP_STATE_OFF 0xA5   // Any other value means on, so blank or unreadable storage can't lock you out
#define INIT_MARK 0xC5

uint8_t apState = AP_STATE_ON;
bool isAPRunning = false;
uint32_t apLastUsedAt = 0;
volatile bool apCloseRequested = false;
volatile uint32_t apCloseRequestedAt = 0;

void loadFromEEPROM() {
  EEPROM.begin(EEPROM_SIZE);
  apState = EEPROM.read(EEPROM_ADDR_AP_STATE);
  // Effect ids 0 and -1 (255) are valid, so only treat them as blank storage if the mark is missing
  bool hasMark = EEPROM.read(EEPROM_ADDR_INIT_MARK) == INIT_MARK;
  uint8_t storedId = EEPROM.read(EEPROM_ADDR_EFFECT_ID);
  if (!hasMark && (storedId == 0 || storedId == 255)) {
    // 可能是首次写入本固件
    saveToEEPROM();
  } else {
    EEPROM.get(EEPROM_ADDR_IS_LIGHT_ON, isLightOn);
    EEPROM.get(EEPROM_ADDR_EFFECT_ID, effectId);
    EEPROM.get(EEPROM_ADDR_EFFECT_SPEED, effectSpeed);
    EEPROM.get(EEPROM_ADDR_LIGHTNESS, lightness);
    EEPROM.get(EEPROM_ADDR_COLORS, colors);
    if (!hasMark) {
      saveToEEPROM();
    }
  }
}

void saveToEEPROM() {
  xSemaphoreTake(eepromMutex, portMAX_DELAY);
  EEPROM.put(EEPROM_ADDR_IS_LIGHT_ON, isLightOn);
  EEPROM.put(EEPROM_ADDR_EFFECT_ID, effectId);
  EEPROM.put(EEPROM_ADDR_EFFECT_SPEED, effectSpeed);
  EEPROM.put(EEPROM_ADDR_LIGHTNESS, lightness);
  EEPROM.put(EEPROM_ADDR_COLORS, colors);
  EEPROM.write(EEPROM_ADDR_INIT_MARK, INIT_MARK);
  EEPROM.commit();
  xSemaphoreGive(eepromMutex);
}

bool saveAPState(uint8_t state) {
  xSemaphoreTake(eepromMutex, portMAX_DELAY);
  EEPROM.write(EEPROM_ADDR_AP_STATE, state);
  bool saved = EEPROM.commit();
  xSemaphoreGive(eepromMutex);
  return saved;
}

LightState getRequestedState() {
  portENTER_CRITICAL(&stateMux);
  LightState state = requestedState;
  portEXIT_CRITICAL(&stateMux);
  return state;
}

void requestState(const LightState &state, LightChange change) {
  portENTER_CRITICAL(&stateMux);
  requestedState = state;
  if (change > requestedChange) {
    requestedChange = change;
  }
  portEXIT_CRITICAL(&stateMux);
}

// Called from loop()
void applyRequestedState() {
  portENTER_CRITICAL(&stateMux);
  LightChange change = requestedChange;
  requestedChange = CHANGE_NONE;
  LightState state = requestedState;
  portEXIT_CRITICAL(&stateMux);
  if (change == CHANGE_NONE) {
    return;
  }
  isLightOn = state.on;
  effectId = state.id;
  effectSpeed = state.speed;
  lightness = state.lightness;
  memcpy(colors, state.colors, sizeof(colors));
  if (change == CHANGE_EFFECT) {
    showEffect();
  } else if (isLightOn) {
    ws2812fx.start();
  } else {
    ws2812fx.stop();
  }
  saveToEEPROM();
}

// Called from loop()
void serviceAP() {
  if (!isAPRunning) {
    return;
  }
  uint32_t now = millis();
  if (apCloseRequested) {
    if (now - apCloseRequestedAt >= AP_CLOSE_DELAY_MS) {
      closeAP();
    }
    return;
  }
  if (apState != AP_STATE_TEMP) {
    return;
  }
  if (WiFi.softAPgetStationNum() > 0) {
    apLastUsedAt = now;
  } else if (now - apLastUsedAt >= AP_IDLE_OFF_MS) {
    saveAPState(AP_STATE_OFF);
    closeAP();
  }
}

void openAP() {
  WiFi.setHostname(hostname);
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(local_ip, gateway, subnet);
  WiFi.softAP(ssid, password);
  isAPRunning = true;
  apLastUsedAt = millis();
  // Print AP Info
  Serial.println("-- Open AP --");
  // Serial.printf("ssid: %s\n", ssid);
  // Serial.printf("password: %s\n", password);
  // Serial.printf("local_ip: %s\n", WiFi.softAPIP().toString());
  // Serial.printf("subnet: %s\n", subnet.toString());
  // Serial.printf("gateway: %s\n", gateway.toString());
  // Serial.println("");
}

void closeAP() {
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  isAPRunning = false;
  Serial.println("-- Close AP --");
}

void setupMDNS() {
  MDNS.begin(hostname);
  MDNS.addService("http", "tcp", http_port);
  MDNS.addServiceTxt("_http", "_tcp", "board", "ESP32");
}

void openHttpServer() {
  // OTA
  setupOTA("/update");
  // index
  httpServer.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", htmlPanel);
  });
  // light post
  httpServer.on(
    "/post", HTTP_POST, [](AsyncWebServerRequest *request) {
      handleHttpPost(request);
    },
    NULL, [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      collectHttpBody(request, data, len, index, total);
    });
  // handle preflight
  httpServer.on("/post", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
    request->send(204);
  });
  // light show panel
  httpServer.on("/post", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", htmlPanel);
  });
  // light get
  httpServer.on("/get", HTTP_GET, [](AsyncWebServerRequest *request) {
    handleHttpGet(request);
  });
  // version
  httpServer.on("/version", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "application/json", "{\"version\":\"" + String(VERSION) + "\"}");
  });
  // wifi off
  httpServer.on("/wifi/off", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!saveAPState(AP_STATE_OFF)) {
      request->send(500, "application/json", "{\"action\":\"" + request->url() + "\",\"message\":\"Could not save the setting, WiFi left on\"}");
      return;
    }
    request->send(200, "application/json", "{\"action\":\"" + request->url() + "\",\"message\":\"Turning off WiFi, it stays off after a restart. Hold BOOT for 3 seconds and release to turn it back on\"}");
    apCloseRequestedAt = millis();
    apCloseRequested = true;
  });
  // light switch
  httpServer.on("/light/switch", HTTP_GET, [](AsyncWebServerRequest *request) {
    LightState state = getRequestedState();
    state.on = !state.on;
    requestState(state, CHANGE_SWITCH);
    request->send(200, "application/json", "{\"action\":\"" + request->url() + "\",\"on\":" + String(state.on) + "}");
  });
  // random effect
  httpServer.on("/light/random", HTTP_GET, [](AsyncWebServerRequest *request) {
    randomEffect();
    handleHttpGet(request);
  });
  // 404
  httpServer.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/plain", "Not found");
  });
  DefaultHeaders::Instance().addHeader("Server", "CubeFX");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "POST, GET, OPTIONS");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "*");
  httpServer.begin();
  Serial.printf("HTTPServer Started: http://%s:%u\n", WiFi.softAPIP().toString(), http_port);
}

// 颜色兼容 rgb hsv hex 输入
// https://colorpicker.me/
uint32_t compatibleColor(JsonVariant item) {
  if (item.is<JsonObject>()) {
    JsonObject color = item.as<JsonObject>();
    if (color.containsKey("r")) {
      uint8_t r = constrain(color["r"], 0, 255);
      uint8_t g = constrain(color["g"], 0, 255);
      uint8_t b = constrain(color["b"], 0, 255);
      return (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b);
    } else if (color.containsKey("h")) {
      uint16_t h = map(color["h"], 0, 360, 0, 65537);
      uint8_t s = map(color["s"], 0, 100, 0, 255);
      uint8_t v = map(color["v"], 0, 100, 0, 255);
      return strip.gamma32(strip.ColorHSV(h, s, v));
    }
  } else if (item.is<String>()) {
    String hexColor = item.as<String>();
    if (hexColor.length() == 6) {
      return strtol(hexColor.c_str(), nullptr, 16);
    }
  }
  return 0;
}

void showEffect() {
  if (!isLightOn) {
    ws2812fx.stop();
  } else if (!ws2812fx.isRunning()) {
    ws2812fx.start();
  }
  ws2812fx.setSpeed(map(255 - effectSpeed, 0, 255, 0, 5000));  // 在 ws2812fx 速度代表帧 ms 延迟，越大越慢
  ws2812fx.setBrightness(constrain(lightness + 1, 0, 255));    // ws2812fx的不明bug，当亮度=0时似乎=255
  ws2812fx.setColor(colors[0]);
  switch (effectId) {
    case 0:
      ws2812fx.setMode((ws2812fx.getMode() + 1) % ws2812fx.getModeCount());
      break;
    case 1:
      ws2812fx.setMode(2);
      break;
    case 2:
      ws2812fx.setMode(0);
      break;
    case 3:
      ws2812fx.setMode(72);
      // ws2812fx.setMode(FX_MODE_CUSTOM);
      // ws2812fx.setCustomMode(waterDropEffect);
      break;
    case 4:
      ws2812fx.setMode(73);
      // ws2812fx.setMode(FX_MODE_CUSTOM);
      // ws2812fx.setCustomMode(starEffect);
      break;
    case 5:
      ws2812fx.setMode(74);
      // ws2812fx.setMode(FX_MODE_CUSTOM);
      // ws2812fx.setCustomMode(customShow);
      break;
    default:
      if (effectId < 0) {
        ws2812fx.setMode(-effectId);
      }
      break;
  }
}

// The body can arrive in several pieces. The request frees _tempObject itself.
void collectHttpBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  if (total > MAX_POST_BYTES) {
    return;
  }
  if (index == 0 && request->_tempObject == NULL) {
    request->_tempObject = malloc(total);
  }
  if (request->_tempObject != NULL && index + len <= total) {
    memcpy((uint8_t *)request->_tempObject + index, data, len);
  }
}

// Runs once the whole body has arrived
void handleHttpPost(AsyncWebServerRequest *request) {
  size_t length = request->contentLength();
  if (length > MAX_POST_BYTES) {
    request->send(413, "application/json", "{\"response\":\"Too Large\"}");
    return;
  }
  JsonDocument doc;
  if (request->_tempObject == NULL || deserializeJson(doc, (const char *)request->_tempObject, length)) {
    request->send(400, "application/json", "{\"response\":\"Bad Request\"}");
    return;
  }
  LightState state = getRequestedState();
  state.on = doc.containsKey("on") ? (doc["on"] == 0 ? 0 : 1) : 1;
  state.id = doc.containsKey("id") ? doc["id"] : state.id;
  state.speed = doc.containsKey("speed") ? constrain(doc["speed"], 0, 255) : state.speed;
  state.lightness = doc.containsKey("lightness") ? constrain(doc["lightness"], 0, 255) : state.lightness;
  if (doc.containsKey("data")) {
    JsonArray data = doc["data"];
    for (int i = 0; i < NUM_PIXELS; i++) {
      state.colors[i] = compatibleColor(data[i]);
    }
  }
  requestState(state, CHANGE_EFFECT);
  request->send(200, "application/json", "{\"response\":\"Received\",\"id\":" + String(state.id) + "}");
}

void handleHttpGet(AsyncWebServerRequest *request) {
  LightState state = getRequestedState();
  JsonDocument doc;
  doc["on"] = state.on ? 1 : 0;
  doc["id"] = state.id;
  doc["speed"] = state.speed;
  doc["lightness"] = state.lightness;
  JsonArray data = doc.createNestedArray("data");
  for (int i = 0; i < NUM_PIXELS; i++) {
    // JsonObject color = data.createNestedObject();
    // color["r"] = (colors[i] >> 16) & 0xFF;
    // color["g"] = (colors[i] >> 8) & 0xFF;
    // color["b"] = colors[i] & 0xFF;
    char colorString[7];
    sprintf(colorString, "%06X", state.colors[i] & 0xFFFFFF);
    data.add(colorString);
  }
  String jsonResponse;
  serializeJson(doc, jsonResponse);
  request->send(200, "application/json", jsonResponse);
}

void handleBtnClick() {
  digitalWrite(BOARD_LED, LOW);
  delay(50);
  digitalWrite(BOARD_LED, HIGH);
  randomEffect();
}

void handleBtnLongPressStart() {
  digitalWrite(BOARD_LED, LOW);  // Held long enough, OK to release
}

// Runs on release: BOOT is a strapping pin, and restarting while it is held could enter download mode
void handleBtnLongPressStop() {
  digitalWrite(BOARD_LED, HIGH);
  saveAPState(AP_STATE_TEMP);
  ESP.restart();
}

void randomEffect() {
  LightState state = getRequestedState();
  state.id = random(-71, 6);
  state.speed = random(50, 201);
  state.lightness = random(50, 201);
  for (int i = 0; i < NUM_PIXELS; i++) {
    state.colors[i] = ws2812fx.color_wheel(random(256));
  }
  requestState(state, CHANGE_EFFECT);
}

// ==============================================================

void setup() {
  // Init IO
  pinMode(BOARD_LED, OUTPUT);
  digitalWrite(BOARD_LED, HIGH);
  // Output startup parameter
  Serial.begin(15200);
  Serial.println("== Initial CubeFX ==");
  loadFromEEPROM();
  requestedState = { isLightOn, effectId, effectSpeed, lightness };
  memcpy(requestedState.colors, colors, sizeof(colors));
  Serial.printf("isLightOn: %d\n", isLightOn);
  Serial.printf("effectId: %d\n", effectId);
  Serial.printf("effectSpeed: %d\n", effectSpeed);
  Serial.printf("lightness: %d\n", lightness);
  Serial.print("colors: ");
  for (int i = 0; i < NUM_PIXELS; i++) {
    Serial.printf("%06X%s", colors[i], (i < NUM_PIXELS - 1) ? ", " : "\n");
  }
  Serial.println("");
  // WS2812FX
  ws2812fx.init();
  // 自定义效果，从 0:72 开始注册
  ws2812fx.setCustomMode(0, F("waterDropEffect"), waterDropEffect);  // 72
  ws2812fx.setCustomMode(1, F("starEffect"), starEffect);            // 73
  ws2812fx.setCustomMode(2, F("customShow"), customShow);            // 74
  showEffect();
  // OneButton
  button.setPressMs(BTN_LONG_PRESS_MS);
  button.attachClick(handleBtnClick);
  button.attachLongPressStart(handleBtnLongPressStart);
  button.attachLongPressStop(handleBtnLongPressStop);
  // WebServer
  if (apState != AP_STATE_OFF) {
    openAP();
    openHttpServer();
    setupMDNS();
  } else {
    Serial.println("-- AP disabled, hold BOOT to enable --");
  }
}

void loop() {
  applyRequestedState();
  ws2812fx.service();
  button.tick();
  serviceAP();
}

// ==============================================================
// ===== 自定义效果 =====

// 水滴效果，从中间扩散
uint16_t waterDropEffect(void) {
  WS2812FX::Segment *seg = ws2812fx.getSegment();
  WS2812FX::Segment_runtime *segrt = ws2812fx.getSegmentRuntime();
  int seglen = seg->stop - seg->start + 1;
  int middle = seg->start + seglen / 2;
  uint16_t dest = segrt->counter_mode_step;
  for (uint16_t i = seg->start; i <= seg->stop; i++) {
    if (i == middle + dest || i == middle - dest) {
      ws2812fx.setPixelColor(i, seg->colors[0]);
    } else if (i == middle + dest + 1 || i == middle - dest - 1) {
      ws2812fx.setPixelColor(i, ws2812fx.color_blend(seg->colors[0], BLACK, 250));
    } else {
      ws2812fx.setPixelColor(i, ws2812fx.color_blend(ws2812fx.getPixelColor(i), BLACK, 200));
    }
  }
  if (dest < middle + 10) {
    segrt->counter_mode_step++;
  } else {
    segrt->counter_mode_step = 0;
    ws2812fx.setCycle();
  }
  if (dest == 0) {
    return seg->speed / 8;
  } else {
    return seg->speed / 16;
  }
}

// 星空效果，随机闪烁，然后渐暗
uint16_t starEffect(void) {
  WS2812FX::Segment *seg = ws2812fx.getSegment();
  int seglen = seg->stop - seg->start + 1;
  for (uint16_t i = seg->start; i <= seg->stop; i++) {
    if (ws2812fx.random8() == 0) {
      uint32_t pixel_color = seg->colors[0];
      // pixel_color = ws2812fx.color_blend(pixel_color, ws2812fx.color_wheel(ws2812fx.random8()), 128);
      ws2812fx.setPixelColor(i, pixel_color);
    } else {
      uint32_t pixel_color = ws2812fx.getPixelColor(i);
      pixel_color = ws2812fx.color_blend(pixel_color, BLACK, 20);
      ws2812fx.setPixelColor(i, pixel_color);
    }
  }
  return seg->speed / 64;
}

uint16_t customShow(void) {
  WS2812FX::Segment *seg = ws2812fx.getSegment();
  for (uint16_t i = seg->start; i <= seg->stop; i++) {
    if (i < sizeof(colors)) {
      ws2812fx.setPixelColor(i, colors[i]);
    }
  }
  ws2812fx.setCycle();
  return seg->speed;
}

// ==============================================================

// OTA
void setupOTA(const String &path) {
  // handler for the /update form page
  httpServer.on(path.c_str(), HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, F("text/html"), htmlUpdate);
  });
  // handler for the /update form POST (once file upload finishes)
  httpServer.on(
    path.c_str(), HTTP_POST,
    [](AsyncWebServerRequest *request) {
      if (Update.hasError()) {
        request->send(200, "text/plain", "FAIL");
      } else {
        request->send(200, "text/html", "<META http-equiv=\"refresh\" content=\"5;URL=/\">Update SUCCESS! Rebooting...");
        delay(1000);
        ESP.restart();
      }
    },
    [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
      if (index == 0 && !final) {
        Serial.setDebugOutput(true);
        Serial.printf("Update: %s\n", filename.c_str());
        uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
        if (!Update.begin(maxSketchSpace, U_FLASH)) {
          Update.printError(Serial);
        }
      }
      if (len) {
        Serial.printf(".");
        if (Update.write(data, len) != len) {
          Update.printError(Serial);
        }
      }
      if (final) {
        if (Update.end(true)) {
          Serial.printf("Update Success: \nRebooting...\n");
        } else {
          Update.printError(Serial);
        }
        Serial.setDebugOutput(false);
      }
    });
}
