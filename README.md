# CubeFX

Inject Colorful lighting into your ZimaCube!

> [!NOTE]
> This is a small update to [CubeFX by Cp0204](https://github.com/Cp0204/CubeFX), who designed and wrote the original firmware. All credit for CubeFX goes to them. This fork only changes the things described below.

## What this fork changes, and why

I use CubeFX on my own ZimaCube. I set the lights how I like them and rarely touch them again, but the board's WiFi access point (AP) came back on after every power cycle, and it interfered with my smart home dongle. That is why I think these changes were needed.

| Change | Why |
| --- | --- |
| The AP stays off after a power cycle once you turn it off | Turning it off was never saved, so it came back every time the board started |
| Hold BOOT for 3 seconds to turn the AP back on. It then turns itself off after 10 minutes with nobody connected | With the AP staying off, there has to be a way back in, and it should not be left on by accident |
| You can build with your own AP password | The default password is public, and the web page and firmware update have no login |
| New web page: larger text, light and dark mode, effect names, and changes that apply straight away | The original page was small and plain, and effects were only shown as numbers |
| Effects `0` and `-1` are remembered after a restart | They were mistaken for empty storage, which reset the settings |
| Requests are read in full, and light changes are applied from the main loop | Avoids problems with split requests, and with the web server and the light effects changing the same data at once |

Version 0.1.4 is running on my ZimaCube 2. I have not tested it on other models.

CubeFX is a **third-party open-source lighting control system** designed for the ZimaCube, based on the ESP32-C3 and WS2812B LED strips. It allows you to customize lighting effects, colors, and speed, and control them through a web page or buttons.

[![GitHub release](https://img.shields.io/github/v/release/Cp0204/CubeFX.svg)](https://github.com/Cp0204/CubeFX/releases/latest) [![GitHub license](https://img.shields.io/github/license/Cp0204/CubeFX.svg)](https://github.com/Cp0204/CubeFX/blob/main/LICENSE)

[![Demo](https://img.youtube.com/vi/K5UVmzoG0bY/mqdefault.jpg)](https://www.youtube.com/watch?v=K5UVmzoG0bY)

[Learn more](https://icewhale.community/t/unleash-the-zimacube-introducing-cubefx-the-open-source-led-strip-firmware/3372)

## Features

* [x] **Multiple Lighting Effects:** Built-in various lighting effects with support for custom effects
* [x] **Control Interface:** Easy control through a web page
* [x] **AP Toggle:** Turn off the WiFi AP and keep it off after a power cycle, reopen it with the BOOT button
* [x] **OTA Update Support:** Update firmware wirelessly without disassembly
* [x] **Multiple Color Formats:** Compatible with RGB, HSV, and HEX color input formats
* [x] **Power-off Memory:** Automatically saves lighting settings to EEPROM, preserving them after power loss
* [ ] ~~**ZimaOS Protocol Compatibility:** Controllable lighting effects using ZimaOS (awaiting official documentation)~~

## Usage

> [!IMPORTANT]
> This fork has no ready-made firmware files yet, so you need to build it yourself. The original project's [releases](https://github.com/Cp0204/CubeFX/releases/latest) and [web installer](https://play.cuse.eu.org/cubefx) install the original CubeFX, without the changes above.

### Build

1. Install [arduino-cli](https://arduino.github.io/arduino-cli/) and the ESP32 core. I used version 3.0.3:

   ```sh
   arduino-cli core update-index --additional-urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   arduino-cli core install esp32:esp32@3.0.3 --additional-urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```

2. Install the libraries:

   ```sh
   arduino-cli lib install ArduinoJson@7.1.0 OneButton@2.6.2 WS2812FX@1.4.7
   export ARDUINO_LIBRARY_ENABLE_UNSAFE_INSTALL=true
   arduino-cli lib install --git-url https://github.com/me-no-dev/AsyncTCP.git https://github.com/me-no-dev/ESPAsyncWebServer.git
   ```

3. Recommended: set your own AP password (8 to 63 characters) by creating `cubefx/secrets.h`. Git ignores this file. Without it, the password is `homecloud`.

   ```cpp
   #define AP_PASSWORD "your-password"
   ```

4. Compile. On an Apple silicon Mac, core 3.0.3 also needs Rosetta. The OTA file is `build/cubefx.ino.bin`. It contains your password, so do not share it.

   ```sh
   arduino-cli compile --fqbn esp32:esp32:esp32c3 --output-dir build cubefx
   ```

### Install with an OTA update

* Connect to the `ZimaCube` AP, the default password is `homecloud`
* Visit http://172.16.1.1/update in your browser
* Upload `cubefx.ino.bin`. Your light settings are kept

### Turning the WiFi back on

The AP stays off after a power cycle. To turn it back on, hold the **BOOT** button for 3 seconds while the board is running, then release. Your light settings are kept. A short press picks a random effect instead.

The button is on the light board inside the 7th bay, so **find it before you turn the WiFi off**.

The AP then turns itself off after 10 minutes with nobody connected.

### Customizing Effects

Connect to the AP and open http://172.16.1.1

> [!TIP]
>
> It is recommended to use a cell phone to connect as close as possible to the 7th-Bay, because its signal is really weak.
>
> If you just can't connect, you can also press **BOOT** key to "touch the blind box" and get a random set of effects. 🎲🎊

Or use other program to **POST** data to `http://172.16.1.1/post` in the following format:

```json
{
    "on": 1,
    "id": 5,
    "speed": 128,
    "lightness": 255,
    "data": [
        {
            "h": 0,
            "s": 100,
            "v": 100
        },
        {
            "r": 0,
            "g": 255,
            "b": 0
        },
        "0000FF"
    ]
}
```

* **on:** Light switch, optional, [0,1]
* **id:** Lighting effect, currently valid range is [-71,5]. Each bead color can be customized when id=5, other effects allow a base color to be defined (but not every effect is supported).
* **speed:** Effect speed, range [0,255]
* **lightness:** Brightness, range [0,255]
* **data:** Supports RGB, HSV, and HEX color input formats, where HEX is a 6-digit hexadecimal color value. HSV format is planned for deprecation, please use RGB or HEX format.

## Donate

Enjoyed CubeFX? This link supports Cp0204, the original author:

<a href="https://buymeacoffee.com/cp0204"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" height="50" width="210" target="_blank"/></a>


## Thank

- [Cp0204/CubeFX](https://github.com/Cp0204/CubeFX), the original project
- [kitesurfer1404/WS2812FX](https://github.com/kitesurfer1404/WS2812FX)
- [IceWhaleTech](https://github.com/IceWhaleTech)