# xtreme house 16 Channel Relay Module

**English** · [Deutsch](README.de.md)

[![Release](https://img.shields.io/github/v/release/dr-apple/xtreme-house-16-channel-relay)](https://github.com/dr-apple/xtreme-house-16-channel-relay/releases)
[![Platform](https://img.shields.io/badge/platform-ESP8266-informational.svg)](https://www.wemos.cc/en/latest/d1/d1_mini.html)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-MQTT%20discovery-41BDF5.svg)](https://www.home-assistant.io/integrations/mqtt/)

![xtreme house](brand/logo.png)

Custom firmware for a 16-channel relay module (MCP23017 over I2C, Wemos D1 mini / ESP8266).
The channels are switch channels for lights, fans, sirens, buzzers, pumps and the like, or shutter channels with a position. Configuration, Wi-Fi, MQTT and updates run in the web interface, no ESPHome needed.

## Install in the browser

**[Open the web installer](https://dr-apple.github.io/xtreme-house-16-channel-relay/)** – works in Chrome or Edge on a desktop computer. Connect the board with a USB data cable, start the installation and pick the serial port. Your saved settings are kept.

## Features

- 16 channels: switch channels or shutters (open/close relays with run time)
- Device types: light, fan, siren, buzzer, timer switch, door opener, screen, socket, pump, valve, speaker, subwoofer, electric heating
- Shutters with live position: the position is reported every second while moving, so Home Assistant shows the progress
- MQTT discovery for Home Assistant, the room is passed as area
- Web interface in German and English, light and dark theme
- Export and import of the configuration, credentials optionally encrypted
- Update check against the GitHub releases or upload of a firmware file
- Reboot button in Home Assistant and in the web interface

## Web interface

Control of all 16 channels, shutters with up/stop/down, switch channels with a switch:

![Control](docs/images/web-steuerung.jpg)

Device status (version, Wi-Fi, IP, signal, MQTT, uptime):

![Status](docs/images/web-status.jpg)

Settings with configuration, network, backup, firmware and system:

![Settings](docs/images/web-einstellungen.jpg)

## First start

1. Power the device. Without Wi-Fi it opens the open setup network `Relais16-Setup` (no password) after 30 s. It switches off as soon as a Wi-Fi network is connected.
2. Open `http://relais16-16-channel-relai.local` or the IP address from your router, and enter Wi-Fi and MQTT on the network page.

## Shutters

A shutter channel drives two relays (open and close). The run time is set per channel in the configuration. While moving, the firmware estimates the position and sends it every second, so Home Assistant shows the progress and not only the start and end.

## MQTT

| Topic | Content |
|---|---|
| `<device>/<channel>/state` | `ON`/`OFF` of a switch channel (`<channel>` e.g. `ch01`) |
| `<device>/<channel>/set` | Command from Home Assistant |
| `<device>/<channel>/position` | Position of a shutter in % (every second while moving) |
| `<device>/<channel>/laufzeit/state` | Run time setting of the channel |
| `<device>/fw/state` | Firmware information for Home Assistant |
| `<device>/reboot/set` | Command `PRESS` reboots the module |

The discovery messages go to `homeassistant/<component>/…`.

## Home Assistant integration

The module is found through MQTT discovery. You link its channels in Home Assistant with the **xtreme house** integration:
[xtreme-house-integration](https://github.com/dr-apple/xtreme-house-integration) (HACS, custom repository).

## HTTP API

| Endpoint | Method | Purpose |
|---|---|---|
| `/api/state` | GET | Device state, channels and positions |
| `/api/relay` | POST | Set a switch channel |
| `/api/cover` | POST | Move a shutter (open, stop, close) |
| `/api/config` | GET / POST | Read and save the configuration |
| `/api/network` | GET / POST | Wi-Fi and MQTT |
| `/api/update/info` | GET | Status of the update check |
| `/api/reboot` | POST | Reboot |
| `/api/export`, `/api/import` | POST | Back up and restore the configuration |

## Development

- PlatformIO, board `d1_mini`: `pio run -e d1_mini`
- Optional `src/secrets.h` with `WIFI1_SSID`, `WIFI1_PASS`, `WIFI2_SSID`, `WIFI2_PASS`, `MQTT_HOST`, `MQTT_USER`, `MQTT_PASS` as start values. The file stays local (see `.gitignore`).
- The web installer serves `docs/firmware/relais16.bin` through GitHub Pages. Copy the new build there with every release.

## License

Free for private use, commercial use only with permission. See [LICENSE](LICENSE). The logo is excluded.
