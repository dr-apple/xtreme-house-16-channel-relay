# xtreme house 16 Channel Relay Module

[English](README.md) · **Deutsch**

[![Release](https://img.shields.io/github/v/release/dr-apple/xtreme-house-16-channel-relay)](https://github.com/dr-apple/xtreme-house-16-channel-relay/releases)
[![Platform](https://img.shields.io/badge/platform-ESP8266-informational.svg)](https://www.wemos.cc/en/latest/d1/d1_mini.html)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-MQTT%20discovery-41BDF5.svg)](https://www.home-assistant.io/integrations/mqtt/)

![xtreme house](brand/logo.png)

Eigene Firmware für ein 16-Kanal-Relaismodul (MCP23017 über I2C, Wemos D1 mini / ESP8266).
Die Kanäle sind Schaltkanäle für Licht, Ventilator, Sirene, Summer, Pumpe und Ähnliches oder Rollladen-Kanäle mit Position. Konfiguration, WLAN, MQTT und Update laufen über die Weboberfläche, ohne ESPHome.

## Installation im Browser

**[Webinstaller öffnen](https://dr-apple.github.io/xtreme-house-16-channel-relay/)** – funktioniert in Chrome oder Edge auf dem Computer. Board per USB-Datenkabel verbinden, Installation starten und den seriellen Port wählen. Deine gespeicherten Einstellungen bleiben erhalten.

## Funktionen

- 16 Kanäle: Schaltkanäle oder Rollläden (Auf-/Zu-Relais mit Laufzeit)
- Gewerke: Licht, Heizlüfter, Elektrische Heizung, Ventilator, Steckdose, Pumpe, Ventil, Rollladen, Garagentor, Leinwand, Sirene, Lautsprecher, Subwoofer, Summer, Türöffner, Zeitschalter, Frei
- Rollläden mit Live-Position: Während der Fahrt wird die Position jede Sekunde gemeldet, Home Assistant zeigt den Verlauf
- [Zeitschaltuhr](#zeitschaltuhr) mit 16 Schaltzeiten, läuft im Gerät ohne Home Assistant (ab 0.1.38)
- [Ventile](#ventile) schließen nach einer festen Höchstzeit von selbst (ab 0.1.38)
- MQTT-Discovery für Home Assistant, der Raum wird als Bereich übergeben. Kanalnamen (ab 0.1.49, vorher 12) und Raumnamen (ab 0.1.47, vorher 16) dürfen 24 Zeichen lang sein
- Weboberfläche auf Deutsch und Englisch, hell und dunkel
- Export und Import der Konfiguration, Zugangsdaten optional verschlüsselt
- Update-Prüfung gegen die GitHub-Releases oder Upload einer Firmware-Datei
- Neustart-Knopf in Home Assistant und über die Weboberfläche

## Weboberfläche

Steuerung aller 16 Kanäle, Rollläden mit Auf/Stopp/Zu, Schaltkanäle mit Schalter:

![Steuerung](docs/images/web-steuerung.jpg)

Gerätestatus (Version, WLAN, IP, Signal, MQTT, Betriebszeit):

![Status](docs/images/web-status.jpg)

Einstellungen mit Konfiguration, Netzwerk, Sicherung, Firmware und System:

![Einstellungen](docs/images/web-einstellungen.jpg)

*Konfiguration*: Name, Gewerk, Raum und Laufzeiten je Kanal:

![Konfiguration](docs/images/web-konfiguration.jpg)

## Erste Inbetriebnahme

1. Gerät mit Strom versorgen. Ohne WLAN öffnet es nach 30 s das offene Setup-Netz `Relais16-Setup` (ohne Passwort). Es schaltet sich ab, sobald ein WLAN verbunden ist.
2. Unter `http://relais16.local` (mit eigenem Gerätenamen `http://<gerätename>.local`, z. B. `keller-verteiler.local`; bis 0.1.41 `http://relais16-<name>.local`) oder der IP-Adresse aus deinem Router unter *Einstellungen → Netzwerk* WLAN und MQTT eintragen. *WLAN suchen* zeigt die Netze in der Nähe, antippen übernimmt den Namen (ab 0.1.37).

**Mehrere Module:** Die MQTT-Kennung wird aus dem Gerätenamen gebildet, jedes Modul braucht deshalb einen eigenen Namen. Bis 0.1.42 zählten nur die ersten 16 Zeichen, zwei Module mit gleichem Namensanfang bekamen dieselbe Kennung. Ab 0.1.43 zählt der ganze Name. Vorhandene Geräte behalten nach dem Update ihre Kennung, bis du sie umbenennst. Beim Umbenennen entsteht in Home Assistant ein neues Gerät.

**Adresse des Relais-Bausteins:** Das Modul sucht den MCP23017 beim Start selbst auf den Adressen `0x20` bis `0x27` und nimmt den ersten, der antwortet (ab 0.1.45, vorher nur `0x20`). Üblich ist SDA an GPIO4 und SCL an GPIO5. Sind die beiden Leitungen an deinem Modul vertauscht, erkennt es das ab 0.1.48 selbst (`sys.i2cSwap` ist dann `true`). `GET /api/state` zeigt die Adresse unter `sys.i2c` als Dezimalzahl, `0` heißt: keiner gefunden, dann schaltet kein Relais.

**Umstieg von Tasmota per WLAN:** Auf einem D1 mini ist neben dem normalen Tasmota meist zu wenig Platz. Erst die Tasmota-Einstellungen sichern, dann `tasmota-minimal.bin.gz` aufspielen und danach die mit gzip gepackte Firmware (`gzip -9 relais16-x.y.z.bin`) hochladen. Alle Ausgänge sind danach aus und die Einstellungen leer, das Setup-Netz öffnet sich. Geprüft mit Tasmota 14.2.0 und 4 MB Flash. Geht dabei etwas schief, hilft nur noch USB.

**WLAN zurücksetzen:** Fünfmal kurz hintereinander den Strom aus- und einschalten (jeweils unter 10 s). Nur die WLAN-Daten werden gelöscht, das Setup-Netz öffnet sich sofort (ab 0.1.37).

**Update-Prüfung vor 0.1.37:** GitHub hat am 26.12.2026 das Zertifikat gewechselt. Ältere Versionen melden beim Prüfen seitdem `http -1`. Dann einmal die neue Firmware-Datei unter *Einstellungen → Firmware* hochladen oder das Update in Home Assistant installieren.

**Neustart unter Last vor 0.1.39:** Viele schnelle Schaltbefehle über Weboberfläche oder HTTP-API und mehrere gleichzeitige Zugriffe während der Update-Prüfung konnten das Modul neu starten. Alle Relais fallen dabei ab. Ab 0.1.39 behoben.

**WLAN nicht wiedergefunden:** Findet das Modul 10 Minuten lang nicht ins WLAN zurück, startet es von selbst neu, aber nur solange kein Ausgang eingeschaltet ist. Ist jemand mit dem Setup-Netz verbunden, wartet es (ab 0.1.40). Uhrzeit und Zeitplan laufen über den Neustart weiter (ab 0.1.41). In 0.1.40 stand der Zeitplan danach still, bis wieder WLAN da war.

## Rollläden

Ein Rollladen-Kanal steuert zwei Relais (Auf und Zu). Die Laufzeiten für Auf und Zu legst du pro Kanal in Millisekunden fest, in der Weboberfläche oder in Home Assistant. Während der Fahrt schätzt die Firmware die Position und sendet sie jede Sekunde. Home Assistant zeigt so den Fortschritt, nicht nur Anfang und Ende. Eine bestimmte Position anfahren kann das Modul nicht, es kennt nur Auf, Zu und Stopp.

Die Position bleibt über einen Neustart, ein Firmware-Update und einen Stromausfall erhalten (ab 0.1.31). Fällt der Strom während einer Fahrt aus, gilt die Position als unbekannt, bis der Rollladen wieder gefahren ist. Eine volle Fahrt nach oben oder unten gleicht die Position immer neu ab. Steht der Rollladen schon in der Endlage, zieht das Relais für dieselbe Richtung nicht noch einmal an (ab 0.1.34). Als Endlage gilt nur eine Fahrt über die volle Laufzeit.

![Rollladen in Home Assistant](docs/images/ha-rollladen.png)

## Zeitschaltuhr

Ab 0.1.38. Bis zu 16 Schaltzeiten mit Uhrzeit, Wochentagen, Kanal und Aktion: *An* und *Aus* für Schaltkanäle, *Auf* und *Zu* für Rollläden. Einstellbar in der Weboberfläche unter *Zeitplan* oder in Home Assistant über die [xtreme-house-integration](https://github.com/dr-apple/xtreme-house-integration) ab 0.1.53.

![Zeitplan](docs/images/web-zeitplan.jpg)

Der Plan liegt im Gerät und läuft ohne Home Assistant und ohne WLAN. Die Uhrzeit holt das Modul vom Router oder aus dem Internet. Nach einem Stromausfall braucht es dafür einmal WLAN. Verpasste Zeiten holt es nicht nach.

## Ventile

Ab 0.1.38. Ein Kanal mit dem Gewerk *Ventil* schließt spätestens nach der eingestellten Zeit, 1 bis 1440 Minuten, voreingestellt sind 30. Den Wert änderst du in der Konfiguration oder in Home Assistant (*Maximale Öffnungszeit*).

![Ventil](docs/images/web-ventil.jpg)

- Die Abschaltung läuft im Gerät und braucht weder WLAN noch MQTT, Home Assistant oder die Uhrzeit.
- Die Zeit zählt ab dem Öffnen. Ein weiterer Befehl zum Öffnen verlängert sie nicht.
- Nach einem Neustart oder Stromausfall ist das Ventil zu.

**Achtung beim Update:** Vorhandene Ventil-Kanäle schließen ab 0.1.38 nach 30 Minuten. Stelle den Wert passend ein. Soll ein Ausgang unbegrenzt an bleiben, wähle das Gewerk *Frei*.

Gegen ein klemmendes Relais oder Ventil hilft die Abschaltung nicht. Nimm für Wasser ein stromlos geschlossenes Ventil und zusätzlich einen Wassersensor.

## MQTT

| Topic | Inhalt |
|---|---|
| `<gerät>/<kanal>/state` | `ON`/`OFF` eines Schaltkanals (`<kanal>` z. B. `ch01`) |
| `<gerät>/<kanal>/set` | `ON` oder `OFF` |
| `<gerät>/<rollladen>/state` | `open`, `opening`, `closed`, `closing` oder `stopped` (`<rollladen>` z. B. `rl01`, Nummer des Auf-Kanals) |
| `<gerät>/<rollladen>/set` | `OPEN`, `CLOSE` oder `STOP` |
| `<gerät>/<rollladen>/position` | Position in % (während der Fahrt jede Sekunde) |
| `<gerät>/<rollladen>/laufzeit/state`, `…/laufzeit/set` | Laufzeit Auf in ms lesen und setzen (Setzen ab 0.1.50) |
| `<gerät>/<rollladen>/laufzeit_zu/state`, `…/laufzeit_zu/set` | Laufzeit Zu in ms lesen und setzen (Setzen ab 0.1.50) |
| `<gerät>/<kanal>/max/state`, `…/max/set` | Maximale Öffnungszeit eines Ventils in Minuten (ab 0.1.38) |
| `<gerät>/plan/state`, `…/plan/set`, `…/plan/info` | Zeitplan als JSON lesen und setzen, planbare Kanäle (ab 0.1.38) |
| `<gerät>/plan_on/state`, `…/plan_on/set` | Zeitschaltuhr `ON` oder `OFF` |
| `<gerät>/plan_next/state` | Nächste Schaltung als Text |
| `<gerät>/availability` | `online` oder `offline`, Home Assistant zeigt das Modul bei einem Ausfall als nicht verfügbar (ab 0.1.34) |
| `<gerät>/fw/state` | Firmware-Information für Home Assistant |
| `<gerät>/reboot/set` | Befehl `PRESS` startet das Modul neu |

`<gerät>` ist `relais16`, mit eigenem Gerätenamen `relais16-<name>`. Die Discovery-Nachrichten gehen unter `homeassistant/<komponente>/…`.

## Home-Assistant-Integration

Das Modul wird über MQTT-Discovery gefunden. Seine Kanäle verknüpfst du in Home Assistant mit der Integration **xtreme house**:
[xtreme-house-integration](https://github.com/dr-apple/xtreme-house-integration) (HACS, benutzerdefiniertes Repository).

## HTTP-API

| Endpunkt | Methode | Zweck |
|---|---|---|
| `/api/state` | GET | Gerätezustand, Kanäle und Positionen |
| `/api/relay?ch=9&v=1` | POST | Schaltkanal ein (`v=1`) oder aus (`v=0`). Kanäle zählen ab **1** |
| `/api/cover?ch=1&a=open` | POST | Rollladen fahren: `open`, `close` oder `stop` |
| `/api/config` | GET / POST | Konfiguration lesen und speichern |
| `/api/plan` | GET / POST | Zeitplan lesen und speichern (ab 0.1.38) |
| `/api/network` | POST | WLAN und MQTT speichern |
| `/api/update` | POST | Firmware-Datei hochladen (`firmware=@…`) |
| `/api/update/check`, `/api/update/info` | POST / GET | Update-Prüfung |
| `/api/reboot` | POST | Neustart |
| `/api/export`, `/api/import` | POST | Konfiguration sichern und wiederherstellen |

## Entwicklung

- PlatformIO, Board `d1_mini`: `pio run -e d1_mini`
- Optional `src/secrets.h` mit `WIFI1_SSID`, `WIFI1_PASS`, `WIFI2_SSID`, `WIFI2_PASS`, `MQTT_HOST`, `MQTT_USER`, `MQTT_PASS` als Startwerte. Die Datei bleibt lokal (siehe `.gitignore`).
- Der Webinstaller liefert `docs/firmware/relais16.bin` über GitHub Pages aus. Bei jedem Release den neuen Build dorthin kopieren.

## Lizenz

Privat frei nutzbar, kommerzielle Nutzung nur mit Zustimmung. Siehe [LICENSE](LICENSE). Das Logo ist davon ausgenommen.
