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
- Device types: light, fan heater, electric heating, fan, socket, pump, valve, shutter, garage door, projector screen, siren, speaker, subwoofer, buzzer, door opener, timer switch, free
- Shutters with live position: the position is reported every second while moving, so Home Assistant shows the progress
- [Timer](#timer) with 16 switching times, runs in the device without Home Assistant (from 0.1.38)
- [Valves](#valves) close by themselves after a fixed maximum time (from 0.1.38)
- MQTT discovery for Home Assistant, the room is passed as area. Channel names (from 0.1.49, 12 before) and room names (from 0.1.47, 16 before) can have 24 characters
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

*Configuration*: name, device type, room and run times per channel:

![Configuration](docs/images/web-konfiguration.jpg)

## First start

1. Power the device. Without Wi-Fi it opens the open setup network `Relais16-Setup` (no password) after 30 s. It switches off as soon as a Wi-Fi network is connected.
2. Open `http://relais16.local` (with your own device name `http://<device-name>.local`, e.g. `basement-panel.local`; up to 0.1.41 `http://relais16-<name>.local`) or the IP address from your router, and enter Wi-Fi and MQTT under *Settings → Network*. *Search Wi-Fi* lists the networks nearby, tap one to take over its name (from 0.1.37).

**Several modules:** the MQTT ID is built from the device name, so every module needs its own name. Up to 0.1.42 only the first 16 characters counted, so two modules whose names started the same got the same ID. From 0.1.43 the whole name counts. Existing devices keep their ID after the update until you rename them. Renaming creates a new device in Home Assistant.

**Relay chip address:** at startup the module looks for the MCP23017 on the addresses `0x20` to `0x27` and uses the first one that answers (from 0.1.45, before that only `0x20`). Usually SDA is on GPIO4 and SCL on GPIO5. If the two lines are swapped on your module, it detects that by itself from 0.1.48 (`sys.i2cSwap` is then `true`). `GET /api/state` shows the address under `sys.i2c` as a decimal number, `0` means none was found and no relay will switch.

**Coming from Tasmota over Wi-Fi:** on a D1 mini there is usually not enough room next to the regular Tasmota. Back up the Tasmota settings first, install `tasmota-minimal.bin.gz`, then upload the firmware packed with gzip (`gzip -9 relais16-x.y.z.bin`). Afterwards all outputs are off, the settings are empty and the setup network opens. Checked with Tasmota 14.2.0 and 4 MB flash. If something goes wrong, only USB helps.

**Reset Wi-Fi:** switch the power off and on five times in a row (less than 10 s each). Only the Wi-Fi credentials are deleted, the setup network opens immediately (from 0.1.37).

**Update check before 0.1.37:** GitHub changed its certificate on 26 December 2026. Older versions report `http -1` since then. Upload the new firmware file once under *Settings → Firmware*, or install the update in Home Assistant.

**Restart under load before 0.1.39:** many quick switching commands through the web interface or HTTP API, and several simultaneous requests during the update check, could restart the module. All relays drop out when that happens. Fixed from 0.1.39.

**Wi-Fi not found again:** if the module has not found its way back to the Wi-Fi for 10 minutes, it restarts by itself, but only while no output is on. It waits while someone is connected to the setup network (from 0.1.40). Time and schedule keep running across the restart (from 0.1.41). In 0.1.40 the schedule stopped after it until the Wi-Fi was back.

## Shutters

A shutter channel drives two relays (open and close). The run times for open and close are set per channel in milliseconds, in the web interface or in Home Assistant. While moving, the firmware estimates the position and sends it every second, so Home Assistant shows the progress and not only the start and end. The module cannot move to a given position, it only knows open, close and stop.

The position survives a restart, a firmware update and a power failure (from 0.1.31). If the power fails while a shutter is moving, its position is unknown until it has moved again. A full run up or down always re-aligns the position. If the shutter is already at its end position, the relay does not switch on again for the same direction (from 0.1.34). Only a run over the full run time counts as reaching the end position.

![Shutter in Home Assistant](docs/images/ha-rollladen.png)

## Timer

From 0.1.38. Up to 16 switching times with time, weekdays, channel and action: *on* and *off* for switch channels, *open* and *close* for shutters. Set them in the web interface under *Schedule* or in Home Assistant with [xtreme-house-integration](https://github.com/dr-apple/xtreme-house-integration) 0.1.53 or later.

![Schedule](docs/images/web-zeitplan.jpg)

The schedule is stored in the device and runs without Home Assistant and without Wi-Fi. The module gets the time from the router or the internet. After a power failure it needs Wi-Fi once for that. Missed times are not caught up.

## Valves

From 0.1.38. A channel of type *Valve* closes at the latest after the configured time, 1 to 1440 minutes, 30 by default. Change the value in the configuration or in Home Assistant (*Maximale Öffnungszeit*).

![Valve](docs/images/web-ventil.jpg)

- The cut-off runs in the device and needs no Wi-Fi, MQTT, Home Assistant or clock time.
- The time counts from opening. Another open command does not extend it.
- After a restart or a power failure the valve is closed.

**Note when updating:** existing valve channels close after 30 minutes from 0.1.38 on. Set a suitable value. If an output has to stay on without a limit, use the type *Free*.

The cut-off does not help against a stuck relay or valve. For water, use a normally closed valve and a water sensor as well.

## MQTT

| Topic | Content |
|---|---|
| `<device>/<channel>/state` | `ON`/`OFF` of a switch channel (`<channel>` e.g. `ch01`) |
| `<device>/<channel>/set` | `ON` or `OFF` |
| `<device>/<shutter>/state` | `open`, `opening`, `closed`, `closing` or `stopped` (`<shutter>` e.g. `rl01`, number of the open channel) |
| `<device>/<shutter>/set` | `OPEN`, `CLOSE` or `STOP` |
| `<device>/<shutter>/position` | Position in % (every second while moving) |
| `<device>/<shutter>/laufzeit/state`, `…/laufzeit/set` | Read and set the open run time in ms (setting from 0.1.50) |
| `<device>/<shutter>/laufzeit_zu/state`, `…/laufzeit_zu/set` | Read and set the close run time in ms (setting from 0.1.50) |
| `<device>/<channel>/max/state`, `…/max/set` | Maximum opening time of a valve in minutes (from 0.1.38) |
| `<device>/plan/state`, `…/plan/set`, `…/plan/info` | Read and set the schedule as JSON, channels that can be scheduled (from 0.1.38) |
| `<device>/plan_on/state`, `…/plan_on/set` | Timer `ON` or `OFF` |
| `<device>/plan_next/state` | Next switching time as text |
| `<device>/availability` | `online` or `offline`, Home Assistant shows the module as unavailable when it fails (from 0.1.34) |
| `<device>/fw/state` | Firmware information for Home Assistant |
| `<device>/reboot/set` | Command `PRESS` reboots the module |

`<device>` is `relais16`, or `relais16-<name>` with your own device name. The discovery messages go to `homeassistant/<component>/…`.

## Home Assistant integration

The module is found through MQTT discovery. You link its channels in Home Assistant with the **xtreme house** integration:
[xtreme-house-integration](https://github.com/dr-apple/xtreme-house-integration) (HACS, custom repository).

## HTTP API

| Endpoint | Method | Purpose |
|---|---|---|
| `/api/state` | GET | Device state, channels and positions |
| `/api/relay?ch=9&v=1` | POST | Turn a switch channel on (`v=1`) or off (`v=0`). Channels count from **1** |
| `/api/cover?ch=1&a=open` | POST | Move a shutter: `open`, `close` or `stop` |
| `/api/config` | GET / POST | Read and save the configuration |
| `/api/plan` | GET / POST | Read and save the schedule (from 0.1.38) |
| `/api/network` | POST | Save Wi-Fi and MQTT |
| `/api/update` | POST | Upload a firmware file (`firmware=@…`) |
| `/api/update/check`, `/api/update/info` | POST / GET | Update check |
| `/api/reboot` | POST | Reboot |
| `/api/export`, `/api/import` | POST | Back up and restore the configuration |

## Development

- PlatformIO, board `d1_mini`: `pio run -e d1_mini`
- Optional `src/secrets.h` with `WIFI1_SSID`, `WIFI1_PASS`, `WIFI2_SSID`, `WIFI2_PASS`, `MQTT_HOST`, `MQTT_USER`, `MQTT_PASS` as start values. The file stays local (see `.gitignore`).
- The web installer serves `docs/firmware/relais16.bin` through GitHub Pages. Copy the new build there with every release.

## License

Free for private use, commercial use only with permission. See [LICENSE](LICENSE). The logo is excluded.
