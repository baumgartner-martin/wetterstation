# Wetterstation (M5Stack AtomS3R)

Innen-Wetterstation mit eigener Firmware (PlatformIO/Arduino) und 3D-gedrucktem Gehäuse (OpenSCAD, PETG, ohne Stützmaterial).
Misst Temperatur, Luftfeuchte, Luftdruck, CO₂, TVOC/eCO₂ und Helligkeit, zeigt die Werte auf dem Display (CO₂-Ampel) und liefert sie als JSON im LAN.

![Wetterstation](bilder/wetterstation_front.jpg)

Weitere Bilder: [Seitenansicht](bilder/wetterstation_seite.jpg), [Kopf innen](bilder/wetterstation_kopf_innen.jpg), [Verdrahtung](bilder/wetterstation_verdrahtung.jpg), [Gehäuseteile](bilder/wetterstation_gehaeuse_teile.jpg), [Druckbett](bilder/druckbett_wetterstation.jpg), [Rendering](gehaeuse/bilder/v22_gesamt.png)

## Hardware

| Teil | Bus | I²C-Adresse |
|---|---|---|
| M5Stack AtomS3R (ESP32-S3, 0,85"-Display) | – | – |
| ENV III: SHT30 (Temp./Feuchte) + QMP6988 (Druck), VCC 3V3 | B: SDA G38, SCL G39 | 0x44, 0x70 |
| SCD41 (CO₂), VCC 3V3 | B: SDA G38, SCL G39 | 0x62 |
| DLight (BH1750, Helligkeit) | A: Grove SDA G2, SCL G1 | 0x23 |
| SGP30 (TVOC, eCO₂) | A: Grove | 0x58 |
| USB-C-Breakout (nur Strom) im Fuss, M3-Schrauben, ruthex-Gewindeeinsätze M3 × 5.7 | – | – |

## Firmware (`firmware/`)

- WLAN-Einrichtung per Captive Portal („Wetterstation-Setup“, zufälliges Passwort nur auf dem Display). **Keine Zugangsdaten im Code.**
- HTTP, nur lesend: `GET /werte` (JSON mit allen Messwerten und Status je Sensor), `GET /health`. mDNS: `wetterstation.local`.
- Update per WLAN (ArduinoOTA): Passwort kommt beim Bauen aus der Umgebungsvariablen `WETTER_OTA_PASS`, einkompiliert wird nur der MD5-Hash. Ohne Variable wird OTA weggelassen und nicht hochgeladen.
- Fehlende Sensoren blockieren nichts und werden alle 30 s neu gesucht; SGP30-Baseline wird im NVS gespeichert.

```bash
cd firmware
pio run                                   # kompilieren
export WETTER_OTA_PASS=<nur Buchstaben/Ziffern>
pio run -t upload                         # erstes Mal per USB
pio run -e ota -t upload                  # danach per WLAN (upload_port in platformio.ini anpassen)
```

## Gehäuse (`gehaeuse/`)

Version 2.2: Fuss 104 × 76 × 21.5 mm, kippbarer Kopf 95 × 36 × 41 mm, ca. 98.5 mm hoch.
OpenSCAD-Quelle `wetterstation.scad`, fertige STLs in `stl/`, Details und Druckhinweise in `LIESMICH.md`.
Gedruckt auf PETG, 0.16–0.2 mm Schichthöhe, 3 Wände, 20 % Gyroid, Support aus.

## Lizenz
- **Firmware** (`firmware/`): MIT, siehe `LICENSE`
- **Gehäuse** (`gehaeuse/`) und Bilder: CC BY-NC-SA 4.0, siehe `gehaeuse/LICENSE.md` – nachbauen und ändern ja, Verkauf nur nach Absprache
