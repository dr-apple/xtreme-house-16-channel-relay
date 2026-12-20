# xtreme house 16 Channel Relay Module

![xtreme house](brand/logo.png)

Eigene Firmware für ein 16-Kanal-Relaismodul (MCP23017 über I2C, Wemos D1 mini / ESP8266).
Konfiguration, WLAN, MQTT und Update laufen über die Weboberfläche, ohne ESPHome.

## Funktionen
- 16 Kanäle: Schalter oder Rollladen (Auf/Zu-Relais, Laufzeit und Live-Position)
- Gewerke wie Licht, Ventilator, Sirene, Summer, Türöffner, Leinwand
- MQTT-Discovery für Home Assistant, Raum wird als Bereich übergeben
- Weboberfläche auf Deutsch und Englisch, hell und dunkel
- Export und Import der Konfiguration, Zugangsdaten optional verschlüsselt

## Erste Inbetriebnahme
1. Gerät mit Strom versorgen. Ohne WLAN öffnet es nach 30 s das offene Setup-Netz `Relais16-Setup` (ohne Passwort). Es schaltet sich ab, sobald ein WLAN verbunden ist.
2. Im Netz unter `http://relais16.local` oder der angezeigten IP die Netzwerk-Seite öffnen und WLAN und MQTT eintragen.

## Entwicklung
- PlatformIO, Board `d1_mini`: `pio run -e d1_mini`
- Optional `src/secrets.h` mit `WIFI1_SSID`, `WIFI1_PASS`, `WIFI2_SSID`, `WIFI2_PASS`, `MQTT_HOST`, `MQTT_USER`, `MQTT_PASS` als Startwerte. Die Datei bleibt lokal (siehe `.gitignore`).

## Lizenz
Privat frei nutzbar, kommerzielle Nutzung nur mit Zustimmung. Siehe [LICENSE](LICENSE). Das Logo ist davon ausgenommen.
