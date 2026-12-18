# Wetterstation-Gehäuse v2.2 (09.11.2026)

Kopf 95 × 36 × 41 · Fuss 104 × 76 × 21.5 · Gesamthöhe ca. 98.5 mm. Alle Teile PETG, ohne Stützmaterial.

## Was ist neu gegenüber v2.1b
- **Kopf 36 tief und 95 lang** (bisher 30 × 89): Platine A (30 × 18, aus 32 × 18 um 2 mm gekürzt) steht **quer** an der Stelle der alten Trennwand,
  in zwei Führungen (Nut 2.0) an Front- und Rückwand, auf dem Lagerblock. Rechts daneben Platz für den Dupont-Stecker Richtung SGP30.
- **Trennwand** nur noch als kurzer Anschlag neben dem Atom (vorne), dahinter frei für Kabel.
- **Ständer-Teilung um 90° gedreht** (bei y = 0): die Fuge liegt seitlich, von vorne nicht sichtbar. Teile heissen jetzt staender_vorne / staender_hinten.
  Passstifte (1.75er Filament) liegen jetzt seitlich.
- **Fuss 104 × 76, Wanne innen 16 hoch** (bisher 100 × 70, 13): ohne Gewichtstasche, ohne Trennrippe ENV | SCD.
- **Senkungen für den Wulst der Gewindeeinsätze:** Ø7 × 0.5 im Rückteil gegenüber den 4 Kopf-Einsätzen, Ø7 × 0.5 oben im Deckel unter dem Flansch
  (Deckel dafür 3 mm statt 2.5), Deckel-Dome mit 0.6 mm Luft zum Wannenboden.
- **Schmale Frontschlitze** (1.0 mm statt 1.8) vor dem SGP30 und vorne am Fuss.
- DLight-Auflage hinten links 5 mm kürzer (Platz für den Stecker).

## Platine A einsetzen
- Bauteil-/Steckerseite zeigt nach **rechts zum SGP30**, Lötseite zum Atom.
- **Stecker-Pins möglichst hinten** (Richtung Rückdeckel) oder vorne oben. Vorne unten stösst ein Dupont-Stecker an den Grove-Stecker des SGP30.
  Tipp: Die Platine lässt sich um 180° drehen (vorne ↔ hinten, oben ↔ unten), die Steckerseite bleibt dabei rechts.
- Der Grove-Stecker am Atom hat bis zur Platine ca. 3 mm für den Kabelbogen – Kabel direkt nach hinten oder oben wegbiegen.

## Geprüft (v2.2)
- Kollision Kopf: Atom, Grove + Kabelbogen, Stiftleisten, SGP30 + Stecker, DLight + Stecker, Platine A + Lötstellen, Adern aus dem Ständer, Schrauben – frei.
- Dupont-Stecker in 5 Lagen geprüft: hinten oben/mitte, vorne oben frei; vorne unten kollidiert mit SGP30-Stecker (siehe oben); hinten unten liegt an den Ständer-Adern an.
- Kippen −15° … +15°: frei. Rückteil aufsetzen (Weg 2–20 mm): frei.
- Fuss: ENV III, SCD41 + Stecker, Platine B + Lötstellen + Adern, USB-C + Stecker, alle Schrauben – frei.
- Wand um alle 13 Einsätze ≥ 1.6 mm. Alle 6 STLs geschlossen (manifold).

## Schrauben / Einsätze
- Kopf 6× M3×16 Senkkopf (4 in ruthex, 2 rechts direkt ins PETG), Fuss 9× M3×8 Senkkopf, 13× ruthex M3 × 5.7 (alte wiederverwendbar).

---

# Wetterstation – Gehäuse v2.1 (Platinen, Strom über USB-C im Fuss, M3 + ruthex)

Fuss 100 × 70 × 18 mm · Kopf 89 × 30 × 41 mm · Gesamthöhe ca. 95 mm
**Alle Teile neu drucken** (`stl/`), Lage wie exportiert, ohne Stützen.
(Die grössere v3 ist verworfen.)

## Konzept
- Kopf: **Platine A** (Lochraster 30 × 13 mm, 4 Bahnen GND/5V/SDA/SCL) steht in zwei Schienen an der Rückwand.
  Atom, SGP30, DLight hängen mit halbierten Grove-Kabeln daran. Der Atom bekommt seinen Strom über den Grove-Port.
- Atom-Stiftleiste (3V3, G38, G39) → 3 Adern direkt nach unten (Bus B).
- Ständer: nur 5 dünne Adern (5V, GND, 3V3, SDA-B, SCL-B).
- Fuss: **USB-C-Breakout** (nur Strom, 5.1 kΩ an CC1/CC2) in der Rückwand, **Platine B** (Lochraster 20 × 30 mm) mit ENV III und SCD41 an Bus B (3.3 V). Hub 1 entfällt.
- Flashen: einmal per USB direkt am Atom vor dem Einbau, danach OTA über WLAN.
- Verdrahtung: `bilder/skizze_v21.png`

## Änderungen gegenüber v2
- Kopf +4 mm länger (Platz für M3-Einsätze neben Zapfen, Atom und DLight)
- Atom-Halt: 3 Druckpunkte neben den Stiftleisten (statt Rippe über den Pins)
- TVOC-Niederhalter entfällt, SGP30 in Führungen mit Nase vorne
- Schienen für Platine A im Rückteil
- Alle Schrauben M3 Senkkopf, Gewinde mit **ruthex M3 × 5.7** (Bohrung Ø4.0, Tiefe 6.7, Wand ≥ 1.6 mm ab Bohrung an allen 13 Einsätzen geprüft)
- v2.1b: Flansch-Einsätze auf r ≈ 13 mm verlegt (vorher ≈1 mm Wand zu Passstift/Fase), Klemm-Einsätze 2.0 mm von der Lagerschale (vorher 1.6), Kopf dafür 89 mm lang
- Einsätze bündig oder 0.2 mm tiefer setzen (ca. 220–230 °C), Wulst an der Teilungsebene/Flanschunterseite abschaben
- Fuss: Deckel-Dome komplett in der Wanne, Ø8 mit Einsatz; Ständerflansch 8 mm mit Einsätzen
- SCD41 im Fuss 1.5 mm nach vorne (Platz für die USB-Platine)

## Geprüft
- Kopf: Atom, Grove-Stecker + Bogen, SGP30 + Stecker, DLight + Stecker, SCD-Pins, Platine A (inkl. Lötstellen und Adern), Schrauben: frei
- Gelenk −15…+15° in 5°-Schritten: frei · Rückteil aufsetzen: frei
- Fuss: ENV III, SCD41 + Stecker, Platine B (inkl. Lötstellen/Adern), USB-Board + Buchse + Stecker aussen, Deckel, Ständer: frei
- Alle Schrauben liegen in Einsätzen bzw. Löchern, Länge passt
- Wandstärken, Überhänge, geschlossene Körper: ok

## Vor dem Druck am echten Teil nachmessen (Montag)
- ruthex M3 × 5.7: empfohlene Bohrung (eingeplant Ø4.0)
- USB-C-Board: Lochabstand (17 mm), Loch ab Buchsenkante (2.5 mm), Überstand Buchse (1.4 mm), Board 21.6 × 12.7
- Lochraster: Platine A auf 30 × 13 mm, Platine B auf 20 × 30 mm zuschneiden

## Schrauben (alle M3 Senkkopf)
- Kopf: 6× **M3×16** von hinten (4 in ruthex, 2 rechts direkt ins PETG)
- Fuss: 3× **M3×8** Wanne → Deckel-Dome · 4× **M3×8** Deckel → Ständerflansch · 2× **M3×8** USB-Board
- ruthex M3 × 5.7: 13 Stück (Kopf 4, Deckel 3, Ständer 4, USB-Sockel 2)

## Druckeinstellungen
- PETG, ca. 250 °C, Bett 75 °C, texturierte PEI, Support aus, Seam Back, Elephant foot 0.15
- Kopf + Ständer 0.16 mm · Fuss 0.2 mm · 3 Wände, Top/Bottom 4, 20 % Gyroid, Aussenwand 80 mm/s
- Einsätze mit dem Lötkolben bei ca. 220–240 °C senkrecht einschmelzen

---

# Ältere Stände – Gehäuse v2 (Riegel neu)

Riegel v2: 84.5 × 30 × 41 mm (vorher 82 × 30 × 49.5). Ständer, Fusswanne und Fussdeckel bleiben, wie gedruckt.
**Neu drucken: nur `stl/riegel_vorne.stl` und `stl/riegel_hinten.stl`** (beide liegen schon richtig, ohne Stützen).

## Was im Riegel v2 anders ist
- Atom um 90° gedreht: USB-C und Grove zeigen zur Riegelmitte, gerades USB-Kabel passt. ESPHome: `rotation: 90` (oder 270).
- Atom sitzt fest: Leisten links, Stützen unten, 2 Anschlagrippen oben, Andrückrippe von hinten.
- Klemmgelenk: Teilungsebene durch die Zapfenachse. Lagerschale 0.1 mm kleiner als der Zapfen, 0.4 mm Fuge zwischen den Hälften (gewollt). Schrauben anziehen → Kopf klemmt. Rastrippe greift bei −15/0/+15° in die Kerben.
- Kabelweg: Fenster in der Trennwand für USB + Grove, Fächerschlitz über dem Zapfen in den Ständer (USB + 1 Grove).
- Kein Hub 2 mehr: Lötstelle (4 Grove-Kabel farbgleich verlötet) liegt unten vorne neben dem Lagerblock.
- SGP30 steht rechts an der Front, Sensoröffnung zur rechten Stirnseite (Schlitze vorne, rechts, unten).
- DLight liegt oben rechts, Fenster nach oben (Logo nach unten). Lichtschlitz 5.5 × 3 mm genau über dem Sensorfenster (Lage aus dem M5-Modell).
- Loch Ø2 unten links für die Seitentaste des Atom (Büroklammer).

## Geprüft (v2)
- Kollisionen Riegelhälften gegen Atom, USB-Stecker (16 mm), Grove-Stecker, USB-Kabelbogen (Ø3.5, R6), SGP30 + Stecker, DLight + Stecker, Lötzone: frei
- Ständer bei −15, −10, −5, 0, 5, 10, 15°: frei (ausser gewollter Klemmung 0.05 mm und Rastrippe)
- Einbauweg Rückteil von hinten: frei
- Wandstärken: keine dünnen Stellen (ausser Schraubenaustritt an den Nasen rechts, gewollt)
- Überhänge: keine kritische Fläche; Schale umschliesst den Zapfen je Hälfte von 2° bis 111° (zusammen 222°)

## Schrauben Riegel
- 6× **M2.5×16 Senkkopf**, alle von hinten (4 Gehäuse + 2 Klemmung neben dem Zapfen)

## Zusammenbau Riegel
1. Kabel vorbereiten: Grove-Kabel kürzen und farbgleich verlöten (schwarz GND, rot 5V, weiss SDA, gelb SCL), Schrumpfschlauch. Atom ca. 6 cm, SGP30 ca. 5 cm, DLight ca. 7 cm, Kabel zum Hub 1 im Fuss ca. 15 cm (lieber etwas länger).
2. Vorderteil auf die Front legen. Atom ins Fenster (Stecker zur Mitte), SGP30 rechts vorne (Grove nach links), DLight oben (Fenster nach oben).
3. USB-C und Grove einstecken. USB-Kabel nach rechts, Bogen nach hinten und von oben in den Schlitz über dem Lager. Grove-Kabel zum Fuss daneben.
4. Lötstelle unten vorne links neben den Lagerblock legen.
5. Ständer mit dem Zapfen in die vordere Lagerschale, Kabel durch den Zapfen in den Ständer.
6. Rückteil aufsetzen, 6× M2.5×16 anziehen, bis der Kopf in jeder Stellung hält.

## Offen (später)
- Fussdeckel: Gewinde der Dome angeschnitten, Schrauben greifen nicht → wird korrigiert, sobald der Kopf funktioniert.

---

# Ältere Stände – Gehäuse v1.3 (Variante A)

Masse: Fuss 100 × 70 × 18 mm · Riegel 82 × 30 × 49.5 mm · Gesamthöhe ca. 108 mm

## Was in v1.2 geprüft wurde

- Alle Teile gegeneinander und gegen Bauteil-Platzhalter (Atom, SGP30, DLight, Hub 1+2, ENV III, SCD41): keine Überschneidung, Riegel bei −15°, 0°, +15°
- Stecker-Platzhalter: SCD41-Dupont in der Manschette, Winkel-USB und Grove unter dem Atom: frei
- Einbauwege: Deckel von oben, Riegel hinten von oben auf den Zapfen, Riegel vorne von vorne, Ständerhälften seitlich: frei
- Wandstärken (Schnitte alle 0.5 mm): keine Wand unter 0.8 mm ausser gewollter Rastrippe und Lochrändern
- Überhänge in Drucklage: keine freie Fläche über 6 mm

## Änderungen

v1.3
- Fussdeckel: Dome hatten nur 0.25 mm Luft zur Wanne → klemmten. Jetzt 0.6 mm Luft + 1 mm Einführschräge, Lippe 0.4 mm.
- Fusswanne: USB-Durchlass war ein 5×5-Loch (Stecker passt nicht durch) → jetzt Schlitz nach oben offen, Kabel von oben einlegen.

v1.2
- Ständer: Passstifte lagen im Schraubloch → nur noch 2 Stifte im Flansch, Flansch Ø 36 statt 32
- Ständer: 3 saubere Raststufen (−15°, 0°, +15°) statt 5 ineinanderlaufender
- Riegel: Schrauben jetzt M2.5 (mehr Wand um die Köpfe), Lagerblock länger, vordere Nutkante 45° (druckbar)
- Schraubenlängen korrigiert (siehe unten)

v1.1
- Fussdeckel: Schraubdome standen über die Wanneninnenwand → zugeschnitten. Passt zur Wanne v1.
- Riegel: Atom 2 mm tiefer, Sensorteil 2 mm länger, Luft über Hub 2

**Kompatibel:** Deckel v1.3 passt auch auf die alte Wanne (gleiche Schraublöcher). Bei der alten Wanne den USB-Durchlass nach oben aufschneiden (5 mm breit).

## Teile (alle ohne Stützmaterial)

| Datei | Lage auf dem Bett | Hinweis |
|---|---|---|
| passtest.stl | wie exportiert | Atom-Fenster + SCD41-Schiene |
| fuss_wanne.stl | Boden unten | |
| fuss_deckel.stl | Oberseite unten | |
| staender_links.stl / _rechts.stl | stehend, Flansch unten | Brim 5 mm empfohlen |
| riegel_vorne.stl | Front unten | |
| riegel_hinten.stl | Rückseite unten | |

## Schrauben und Kleinteile

- 4× **M2.5×25** Zylinderkopf – Riegel hinten → vorne
- 1× **M3×10** Zylinderkopf + Federscheibe – Riegel-Klemmung (vor Hub 2 einsetzen!)
- 4× **M3×6** – Ständer-Flansch von unten durch den Deckel
- 3× **M3×12 Senkkopf** – Wanne von unten an den Deckel
- 2 Stücke 1.75-Filament à 6 mm als Passstifte im Ständerflansch
- 4 Gummifüsse Ø10 mm
- Gewicht: Stahlteile/Muttern in die Tasche hinten rechts (16.8 × 12.8 × 9 mm)
- USB-C-Kabel mit **seitlich** gewinkeltem, schlankem Stecker (≤ 6 mm dick), kurze Grove-Kabel, 1 Grove-Dupont

## Zusammenbau

1. Wanne: ENV III links, Hub 1 rechts vorne, SCD41 kopfüber auf die Schienen, Gewicht hinten rechts.
2. Kabel in eine Ständerhälfte legen, zweite Hälfte mit Stiften aufsetzen.
3. Ständer mit 4× M3×6 von unten an den Deckel schrauben.
4. Deckel auf die Wanne, 3× M3×12 Senkkopf von unten.
5. Riegel hinten von oben auf den Zapfen, M3×10 + Federscheibe durch den Schlitz in den Zapfen. Danach Hub 2 einlegen.
6. Riegel vorne: Atom ins Fenster, SGP30 vor die Schlitze, DLight oben. Hälften mit 4× M2.5×25 verschrauben.

## Noch am echten Teil zu prüfen

- Reset-Taste des AtomS3R: Lage unbekannt, Loch sitzt links an der Seite
- Hub: Lage der Buchsen
- ENV III / SGP30: 32 × 24 × 8 mm angenommen
- Winkel-USB und Grove gleichzeitig am Atom einstecken (Buchsen liegen eng)

`pruefung_kollision.scad` enthält die Kollisionsprüfung.
