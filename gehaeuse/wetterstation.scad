// =====================================================================
//  Wetterstation – Gehäuse (Variante A)  ·  OpenSCAD, parametrisch
//  Drucker: QIDI Plus4 · Material: PETG · alle Teile ohne Stützmaterial
//
//  Teile (Variable "teil" setzen, dann F6 + "Export STL"):
//    zusammenbau       Vorschau aller Teile (nicht drucken)
//    fuss_wanne        Fuss unten: ENV III, SCD41, Platine B, USB-C
//    fuss_deckel       Fuss oben, Ständer wird hier angeschraubt
//    staender_vorne    Ständer-Halbschale vorne (v2.2: Teilung y=0, Fuge seitlich; stehend drucken)
//    staender_hinten   Ständer-Halbschale hinten
//    riegel_vorne      Riegel vorne: Atom (90° gedreht), SGP30, DLight, Lagerschale
//    riegel_hinten     Riegel hinten: Lagerschale, Schrauben (6× M3×16 Senkkopf)
//    passtest          kleiner Testdruck: Atom-Fenster + SCD41-Halter
//
//  Koordinaten: x = Breite (links→rechts), y = Tiefe (vorne = minus),
//               z = Höhe. Alle Masse in mm.
// =====================================================================

teil    = "zusammenbau";
neigung = 0;      // nur Vorschau: Riegel kippen (-15 … +15)
$fn     = 64;

// ---------------- Allgemein ----------------
tol      = 0.25;  // Spiel für Bauteil-Taschen (per Passtest bestätigt)
spiel_lang = 0.6; // Spiel für lange Steckteile Druckteil↔Druckteil (Dome im Fuss)
spiel_lippe = 0.4;// Spiel Zentrierlippe Deckel↔Wanne
wand     = 2;     // Wandstärke
schlitz  = 1.8;   // Breite Lüftungsschlitze
steg     = 1.8;   // Steg zwischen Schlitzen
schlitz_v = 1.0;  // v2.2: schmale Schlitze auf Sichtseiten (Sensor scheint nicht durch)
steg_v   = 1.8;
senk_ins = [7, 0.5]; // v2.2: Senkung Ø × Tiefe gegenüber jedem Einsatz (Platz für den Wulst)
m3_kern  = 2.6;   // Bohrung für M3 selbstschneidend
m3_durch = 3.4;   // Durchgang M3
m3_kopf  = 6.0;   // Kopf M3 (Senkung/Ansenkung)
stift_d  = 1.9;   // Passstift-Löcher (Filament 1.75 als Stift)
m25_kern = 2.1;   // Riegel-Schrauben M2.5
m25_durch= 2.9;
m25_kopf = 5.0;

// ---------------- Bauteile (bitte nachmessen) ----------------
atom_b   = 24.0;  // AtomS3R Breite (x)
atom_h   = 24.0;  // AtomS3R Höhe (z)
atom_t   = 12.9;  // AtomS3R Tiefe (y)
atom_lippe = 0.8; // Rand, der das Display vorne hält (Taste bleibt frei)

unit_l   = 32;    // ENV III / SGP30 / DLight Länge
unit_b   = 24;    // … Breite
unit_t   = 8;     // … Dicke

scd_l    = 22;    // SCD41-Platine Länge
scd_b    = 14;    // … Breite
scd_h    = 22;    // Gesamthöhe Sensor + Platine + Stifte + Dupont
scd_pcb  = 1.6;   // Platinenstärke
scd_sensor_h = 7; // Höhe Sensorgehäuse (Metall)
scd_stift_rand = 2.5; // Stiftreihe ab Platinenende
scd_dy   = -1.5;  // v2.1: SCD41 1.5 mm nach vorne (Platz für die USB-Platine hinten)
scd_luft = 3;     // Luftspalt unter dem Sensor (liegt kopfüber)


// ---------------- Riegel v2.2 ----------------
// v2.2: 36 tief, 95 lang, Trennwand nur noch als Anschlag vor dem Atom, Platine A quer in Führungen
// v2.1: kein USB im Kopf (Strom kommt über Platine A), Platine A an der Rückwand,
//       3 Druckpunkte auf dem Atom, M3 + ruthex-Einsätze
// Atom 90° gedreht (Stecker zeigen zur Mitte), kein Hub im Riegel (Lötstelle),
// Klemmgelenk: Teilungsebene durch die Zapfenachse, Hälften klemmen den Zapfen.
riegel_l  = 95;   // Länge (x) – v2.2: +6 mm für Platine A quer + Dupont-Stecker
riegel_t  = 36;   // Tiefe (y) – v2.2: +6 mm (Platine A 30 lang steht quer)
riegel_r  = 7;    // Eckenradius (Frontansicht)
riegel_z0 = -4;   // Unterkante (Lagerachse = 0)
lager_r   = 7;    // Lagerzapfen-Radius (Ständerkopf)
lager_l   = 20;   // Lagerzapfen-Länge
lager_y   = 4.5;  // Achse liegt 4.5 mm hinter Riegelmitte = Teilungsebene
lager_spiel = -0.05; // Lagerschale 0.1 mm kleiner im Ø  → klemmt
fuge      = 0.4;  // Spalt zwischen den Hälften = Klemmweg
schale    = 2.5;  // Wand um den Zapfen
block_z1  = 9.5;  // Oberkante Lagerblock
kippen    = 15;   // max. Neigung ±
atom_luft_oben = 2;  // Atom sitzt 2 mm unter der Decke (Anschlagrippen)

// Lage der Bauteile (Riegelkoordinaten, x=0 links, y=0 Mitte, z=0 Achse)
yv        = -riegel_t/2;          // Front aussen
yvi       = yv + wand;            // Front innen
yhi       = riegel_t/2 - wand;    // Rückwand innen
boden_i   = riegel_z0 + wand;     // Boden innen
achse_x   = riegel_l/2;
sgp_x1    = riegel_l - wand - 0.5;        // SGP30 steht rechts an der Front (Ecken r≈4)
sgp_x0    = sgp_x1 - unit_b;              // 24 × 24 × 8
sgp_y0    = yvi + tol;
sgp_y1    = sgp_y0 + unit_t;
sgp_z0    = 0;
dl_z0     = sgp_z0 + unit_b + 2.75;       // DLight liegt oben, Fenster nach oben
dl_x1     = riegel_l - riegel_r - tol;    // Oberkante DLight muss vor der Eckrundung enden
dl_x0     = dl_x1 - unit_l;               // Grove-Ende links
dl_y0     = -11.75;
dl_y1     = dl_y0 + unit_b;
dl_fenster = [dl_x0 + 24, dl_y0 + unit_b/2];  // laut M5-Modell: Mitte, 24 mm ab Grove-Ende
riegel_z1 = dl_z0 + unit_t + tol + wand;
riegel_h  = riegel_z1 - riegel_z0;
atom_x0   = wand + 1;
atom_x1   = atom_x0 + atom_b;
atom_y1   = yvi + atom_t;                 // Rückseite Atom
atom_z1   = riegel_z1 - wand - tol - atom_luft_oben;
atom_z0   = atom_z1 - atom_h;
stecker_z = (atom_z0 + atom_z1)/2;        // USB-C + Grove mittig auf der Steckerseite
trenn_x0  = atom_x1 + tol;
trenn_x1  = trenn_x0 + 2.5;
block_x0  = achse_x - lager_l/2 - 1.5;
block_x1  = sgp_x0 - 0.05;
reset_pos = [atom_x1 - 16.5, yvi + 3.39 + 3.4];   // Seitentaste (unten am gedrehten Atom)

// Schrauben M3×16 Senkkopf, alle von hinten: [x, z, d_dom, y_vorne, ruthex?]
//   y_vorne = Beginn des Doms im Vorderteil (yv = durchgehend ab Front, 99 = Nase mit 45°)
//   ruthex = 1: Gewindeeinsatz M3×5.7 im Vorderteil, 0: M3 direkt ins PETG (Nasen rechts)
ins_d = 4.0;   // ruthex M3×5.7: Bohrung Ø4.0 (Herstellerangabe, am echten Teil prüfen)
ins_t = 6.7;   // Bohrtiefe = Einsatzlänge + 1 mm
m3_senk = 6.5; // Senkung für M3 Senkkopf (Kopf Ø6)
schrauben = [
    [5.2,       riegel_z0+5.5, 8,   yv, 1],      // unten links
    [trenn_x1+1.75, riegel_z1-4.7, 8, yv, 1],    // oben Mitte
    [achse_x-lager_l/2-0.3-2.0-ins_d/2, 2.5, 8, yv, 1],  // Klemmung links (2.0 mm Wand zur Lagerschale)
    [achse_x+lager_l/2+0.3+2.0+ins_d/2, 2.5, 8, -4, 1],  // Klemmung rechts
    [riegel_l-4.7, riegel_z0+5, 5.5, 99, 0],     // rechts unten (Nase mit 45°)
    [riegel_l-4.7, 18,          5.5, 99, 0]];    // rechts Mitte  (Nase mit 45°)
// Stiftleisten auf der Atom-Rückseite (aus M5-Modell): z = atom_z0+3…5.7 und +18…21, x = 3…18
atom_druckpunkte = [[atom_x1-3, atom_z0+2.5], [atom_x1-3, atom_z1-2.5], [atom_x0+2.5, (atom_z0+atom_z1)/2]];
// Platine A (Lochraster) steht quer (Ebene x = const) auf dem Lagerblock, Bauteil-/Steckerseite zum SGP30
plA = [30, 18];                       // Länge (y) × Höhe (z) – 32er Platine um 2 mm kürzen
plA_t  = 1.6;
plA_x0 = achse_x - 6.5;               // links neben dem Kabelschlitz (Schlitz ab achse_x-4)
plA_z0 = block_z1;                    // steht auf dem Lagerblock
plA_nut = 2.0;                        // Nutbreite der Führungen

// ---------------- Ständer ----------------
st_h      = 40;   // Deckel-Oberkante bis Lagerachse
flansch_r = 18;
flansch_t = 8;    // v2.1: ruthex M3 im Flansch, M3×8 von unten durch den Deckel
manschette_r = 11; manschette_h = 14;
hals_r    = 6.5;
bohrung_r = 5;    // Kabelkanal im Hals
manschette_i = 9; // innen (SCD41-Stecker ragt hinein)

// ---------------- Fuss ----------------
fuss_l = 104; fuss_b = 76; fuss_r = 24;   // v2.2: grösser (bisher 100 × 70)
wanne_h = 18.5; boden = 2.5; deckel_t = 3.0;   // v2.2: innen 16 hoch; Deckel 3 (Senkung für Einsatz-Wulst)
dome_luft = 0.6;  // v2.2: Luft Dom ↔ Wannenboden (Platz für Einsatz-Wulst, Schraube zieht zusammen)
dome_d   = 8;     // Deckel-Dome mit ruthex M3 (Wand ≥ 2 mm)
// Dome komplett innerhalb der Wanne: Abstand zur Innenwand ≥ 1 mm + Spiel
dome_pos = [[fuss_l/2-wand-spiel_lang-dome_d/2-1, 0], [0, -(fuss_b/2-wand-spiel_lang-dome_d/2-1)], [-12, fuss_b/2-wand-spiel_lang-dome_d/2-1]];
// USB-C-Breakout (PENGLIN, 21.6 × 12.7, Löcher Ø3.2 im Abstand 17 mm an der Buchsenseite) – am echten Teil nachmessen!
usbc_x      = 15;     // Mitte des Boards an der Rückwand (muss vor der Eckrundung enden)
usbc_l      = 21.6;   // entlang der Wand
usbc_b      = 12.7;   // in den Fuss hinein
usbc_loch_a = 17;     // Lochabstand
usbc_loch_r = 2.5;    // Lochmitte ab Buchsenkante
usbc_ueber  = 1.4;    // Buchse steht über die Boardkante
usbc_sockel = 5;      // Sockelhöhe über dem Boden (ruthex braucht 6.7 mm Tiefe)
// Platine B (Lochraster) im Fuss
plB = [20, 30];       // x × y
plB_pos = [25, 1];    // Mitte
flansch_pos = [[6,-11.5],[-6,-11.5],[11.3,6.5],[-11.3,6.5]]; // Ständer-Schrauben (r≈13: ≥2 mm Wand um die Einsätze)
env_pos  = [-32, -4];      // Mitte ENV III (quer: 24 in x, 32 in y, Stecker vorne)
env_dim  = [24, 32];
kabel_x  = 14;             // USB-Austritt hinten
kabel_d  = 4.6;            // Schlitzbreite für USB-Kabel (Kabel-Ø + Luft)

// =====================================================================
//  Hilfsformen
// =====================================================================
module rr2d(l, b, r) offset(r=r) square([l-2*r, b-2*r], center=true);

module schlitzreihe(x0, x1, z0, z1, dicke, sb=schlitz, st=steg) {
    for (x = [x0 : sb+st : x1-sb])
        translate([x, -dicke/2, z0]) cube([sb, dicke, z1-z0]);
}

// Fächer-Schlitz um die Kippachse (x-Achse), für ±kippen
module faecher(x0, x1, halb_y, r_aussen) {
    hull() for (a = [-kippen-3, kippen+3])
        rotate([a,0,0]) translate([x0, -halb_y, 0]) cube([x1-x0, 2*halb_y, r_aussen]);
}

// =====================================================================
//  RIEGEL v2
// =====================================================================
module riegel_aussen(e=0) {
    r = riegel_r - e;
    hull() for (x=[e+r, riegel_l-e-r], z=[riegel_z0+e+r, riegel_z1-e-r])
        translate([x, yv+e, z]) rotate([-90,0,0]) cylinder(r=r, h=riegel_t-2*e);
}

// Lagerblock: vorne mit 45°-Rampe (druckbar), hinten voll bis zur Rückwand
module lagerblock() {
    R  = lager_r + lager_spiel + schale;
    s  = 0.7071;
    tp = [lager_y - R*s, R*s];                 // Tangentenpunkt 45°
    fu = [tp[0] - (tp[1] - boden_i), boden_i]; // Fuss der Rampe auf dem Boden
    translate([block_x0, 0, 0]) rotate([90,0,90]) linear_extrude(block_x1-block_x0)
    intersection() {
        union() {
            hull() {
                translate([lager_y, 0]) circle(r=R);
                translate([fu[0], riegel_z0]) square([0.01, fu[1]-riegel_z0+0.01]);
                translate([lager_y, riegel_z0]) square([0.01, 0.01]);
            }
            translate([lager_y, riegel_z0]) square([yhi-lager_y+0.5, block_z1-riegel_z0]);
        }
        translate([-50, riegel_z0]) square([100, block_z1-riegel_z0]);
    }
}

// Freiraum für Hals + Kehle des Ständers über den ganzen Kippbereich
module halsfreiraum() {
    translate([achse_x, lager_y, 0]) hull() for (a=[-kippen-2, 0, kippen+2]) rotate([a,0,0]) {
        translate([-lager_l/2-0.5, 0, 0]) rotate([0,90,0]) cylinder(r=lager_r*0.75+0.5, h=lager_l+1);
        translate([0, 0, -lager_r-4-6]) cylinder(r=hals_r+0.5, h=lager_r+4+6);   // Hals reicht bis zur Achse
    }
}

// Schraubnase rechts (Vorderteil): vorne 45° angeschrägt → ohne Stützen druckbar
module nase(x, z, d) {
    intersection() {
        hull() {   // Nase an die Stirnwand angebunden
            translate([x, -10, z]) rotate([-90,0,0]) cylinder(d=d, h=lager_y+10);
            translate([riegel_l-wand-0.01, -10, z-d/2]) cube([1, lager_y+10, d]);
        }
        // Ebene: y >= (sgp_y1+0.5) + (riegel_l-wand - x')
        translate([riegel_l-wand, sgp_y1+0.5, z-d]) rotate([0,0,45]) cube([30, 30, 2*d]);
    }
}

module riegel_roh() {
    difference() {
        union() {
            difference() { riegel_aussen(); riegel_aussen(wand); }
            intersection() { riegel_aussen(0.01); union() {
                // v2.2: Trennwand nur noch als seitlicher Anschlag neben dem Atom (vorne), hinten frei für Kabel
                translate([trenn_x0, yv, riegel_z0]) cube([trenn_x1-trenn_x0, atom_t+wand+1, riegel_h]);
                lagerblock();
                // Schraubdome
                for (s = schrauben) if (s[3] < 90) intersection() {
                    translate([s[0], s[3], s[1]]) rotate([-90,0,0]) cylinder(d=s[2], h=yv+riegel_t-s[3]);
                    if (s[3] > yv) translate([0, -50, -50]) cube([block_x1, 100, 100]);   // Klemmung rechts: im Block bleiben
                    else translate([-1, -50, -50]) cube([riegel_l+2, 100, 100]);
                }
                for (s = schrauben) if (s[3] > 90) {
                    nase(s[0], s[1], s[2]);
                    translate([s[0], lager_y, s[1]]) rotate([-90,0,0]) cylinder(d=s[2], h=riegel_t);
                }
            }}
        }
        // Fenster in der Trennwand für USB-C + Grove (nur Vorderteil)
        translate([trenn_x0-0.01, yvi, stecker_z-7]) cube([trenn_x1-trenn_x0+0.02, lager_y-yvi+0.1, 14]);
        // Lagerschale (Zapfen), Hals-Freiraum, Kabel-Fächer
        translate([achse_x-lager_l/2-0.3, lager_y, 0]) rotate([0,90,0])
            cylinder(r=lager_r+lager_spiel, h=lager_l+0.6);
        halsfreiraum();
        translate([0, lager_y, 0]) faecher(achse_x-4, achse_x+4, 2.6, block_z1+lager_r);
        // Atom-Fenster vorne (mit Lippe)
        translate([atom_x0+atom_lippe, yv-1, atom_z0+atom_lippe])
            cube([atom_b-2*atom_lippe, wand+2, atom_h-2*atom_lippe]);
        // Schlitze oben über dem Atom (Wärme raus), quer zur Druckrichtung
        for (x = [9 : schlitz+steg : 19])
            translate([x, yvi+2, riegel_z1-wand-1]) cube([schlitz, 8, wand+2]);
        // Schlitze unten unter dem Atom (Zuluft) – Reset-Loch frei lassen
        for (x = [13 : schlitz+steg : 22])
            translate([x, yvi+3, riegel_z0-1]) cube([schlitz, 7, wand+2]);
        // Schlitze hinten: Atom + Sensorteil
        translate([0, riegel_t/2-wand/2, 0]) {
            schlitzreihe(atom_x0+3, atom_x1-3, atom_z0+3, atom_z1-3, wand+1);
            schlitzreihe(achse_x-9.5, achse_x+8.5, block_z1+2.5, sgp_z0+23, wand+1);
            schlitzreihe(sgp_x0+4, sgp_x1-4, sgp_z0+3, sgp_z0+21, wand+1);
        }
        // Schlitze vorne vor dem SGP30
        translate([0, yv+wand/2, 0]) schlitzreihe(sgp_x0+8, sgp_x1-1, sgp_z0+3, sgp_z0+21, wand+1, schlitz_v, steg_v);
        // Schlitze rechte Stirnseite (Sensoröffnung SGP30 zeigt hierhin)
        for (z = [sgp_z0+5 : schlitz+steg : sgp_z0+20])
            translate([riegel_l-wand-1, sgp_y0+0.5, z]) cube([wand+2, unit_t-1.5, schlitz]);
        // Schlitze unten unter dem SGP30
        for (x = [sgp_x0+5 : schlitz+steg : sgp_x1-6])
            translate([x, sgp_y0+0.5, riegel_z0-1]) cube([schlitz, unit_t-1.5, wand+2]);
        // Lichtfenster DLight (Schlitz über dem Sensorfenster)
        translate([dl_fenster[0]-2.75, dl_fenster[1]-1.5, riegel_z1-wand-1]) cube([5.5, 3, wand+2]);
        // Reset/Seitentaste (Büroklammer von unten)
        translate([reset_pos[0], reset_pos[1], riegel_z0-1]) cylinder(d=2, h=wand+2, $fn=24);
    }
    // Rastrippe in der Lagerschale (oben, greift in die Kerben des Zapfens)
    translate([achse_x-lager_l/2, lager_y, lager_r+lager_spiel]) rotate([0,90,0]) cylinder(r=0.5, h=4, $fn=16);
}

module riegel_vorne_teil() {
    difference() {
        union() {
            intersection() {
                riegel_roh();
                translate([-1, yv-1, riegel_z0-1]) cube([riegel_l+2, lager_y-fuge/2-yv+1, riegel_h+2]);
            }
            intersection() { riegel_aussen(0.01); union() {
                // Atom: Leiste links, Stützen unten, Anschläge oben
                translate([wand, yvi, atom_z0]) cube([atom_x0-tol-wand, atom_t-1, atom_h]);
                for (x = [atom_x0-tol, atom_x1-3]) translate([x, yvi, boden_i-0.01])
                    cube([3+tol, atom_t-1, atom_z0-tol-boden_i+0.01]);
                for (x = [5, 20]) translate([x, yvi, atom_z1+tol]) cube([3, atom_t-2, riegel_z1-wand-atom_z1-tol+0.01]);
                // SGP30: Stützen unten
                for (x = [sgp_x0+1, sgp_x1-4]) translate([x, yvi, boden_i-0.01])
                    cube([3, unit_t, sgp_z0-tol-boden_i+0.01]);
                // SGP30: Führung links oben/unten mit kleiner Nase hinter die Unit (statt Niederhalter)
                for (z = [sgp_z0, sgp_z0+unit_b-4]) translate([sgp_x0-tol-1.6, yvi, z]) {
                    cube([1.6, unit_t+tol+1.2, 4]);
                    translate([0, unit_t+tol, 0]) cube([1.6+1.2, 1.2, 4]);
                }
                // DLight: Auflage vorne
                translate([dl_x0+1, yvi-0.01, dl_z0-tol-1.25]) cube([unit_l-2, dl_y0-yvi+1.25, 1.25]);
                // Platine A: Führung an der Frontwand (Nut 2.0)
                plA_fuehrung(yvi-0.01, 1);
            }}
        }
        // Einsätze (ruthex M3) bzw. Kernlöcher M3, jeweils ab der Teilungsebene
        for (s = schrauben) translate([s[0], lager_y-fuge/2+0.01, s[1]]) rotate([90,0,0])
            if (s[4]==1) cylinder(d=ins_d, h=ins_t);
            else cylinder(d=m3_kern, h=lager_y+1.5);
    }
}

module riegel_hinten_teil() {
    difference() {
        union() {
            intersection() {
                riegel_roh();
                translate([-1, lager_y+fuge/2, riegel_z0-1]) cube([riegel_l+2, riegel_t, riegel_h+2]);
            }
            intersection() { riegel_aussen(0.01); union() {
                // Atom-Andrücker: 3 Druckpunkte neben den Stiftleisten (0.2 mm Vorspannung)
                for (p = atom_druckpunkte) translate([p[0]-1.5, atom_y1-0.2, p[1]-1.5]) cube([3, yhi-atom_y1+0.21, 3]);
                // Platine A: Führung an der Rückwand (Nut 2.0)
                plA_fuehrung(yhi+0.01, -1);
                // DLight: Auflage hinten
                translate([dl_x0+6, dl_y1-1.25, dl_z0-tol-1.25]) cube([unit_l-7, yhi-dl_y1+1.26, 1.25]);   // v2.2: links 5 mm kürzer (Platz für Dupont-Stecker)
            }}
        }
        // v2.2: flache Senkung gegenüber den Einsätzen (Wulst vom Einpressen)
        for (s = schrauben) if (s[4]==1) translate([s[0], lager_y+fuge/2-0.01, s[1]]) rotate([-90,0,0])
            cylinder(d=senk_ins[0], h=senk_ins[1]+0.01);
        // Durchgang + Senkung (M3 Senkkopf, 90°) von hinten
        for (s = schrauben) translate([s[0], lager_y, s[1]]) rotate([-90,0,0]) {
            cylinder(d=m3_durch, h=riegel_t);
            translate([0,0,riegel_t/2-lager_y-(m3_senk-m3_durch)/2]) cylinder(d1=m3_durch, d2=m3_senk, h=(m3_senk-m3_durch)/2+0.01);
        }
    }
}


// Platine A: zwei Rippen mit 2.0 mm Nut an einer Wand (y0 … y0+2.5), Höhe = Platinenhöhe
// Atom-Seite 2.5 tief, Stecker-Seite nur 1.6 tief (Dupont-Stecker darf bis 1.2 mm an die Plattenkante)
module plA_fuehrung(wand_y, richtung) {   // richtung +1: Frontwand (nach hinten), -1: Rückwand
    xc = plA_x0 + plA_t/2;
    for (r = [[xc-plA_nut/2-1.4, 2.5], [xc+plA_nut/2, 1.6]])
        translate([r[0], richtung > 0 ? wand_y : wand_y - r[1], plA_z0-0.01]) cube([1.4, r[1], plA[1]]);
}

// =====================================================================
//  STÄNDER (zwei Halbschalen, v2.2: Teilung bei y = 0 → Fuge seitlich)
// =====================================================================
module staender_voll() {
    difference() {
        union() {
            // Flansch mit Fase
            cylinder(r1=flansch_r, r2=flansch_r-1, h=flansch_t);
            // Manschette → Hals (geschwungen)
            rotate_extrude() polygon(concat(
                [[0,0],[manschette_r,0],[manschette_r,manschette_h]],
                [for (i=[0:10]) let(t=i/10) [manschette_r-(manschette_r-hals_r)*(1-pow(1-t,2)), manschette_h+8*t]],
                [[hals_r, st_h],[0, st_h]]));
            // Lagerzapfen (quer, Achse x) mit 45°-Kehle darunter (druckbar ohne Stützen)
            translate([-lager_l/2, 0, st_h]) rotate([0,90,0]) cylinder(r=lager_r, h=lager_l);
            hull() {
                translate([-lager_l/2, 0, st_h]) rotate([0,90,0]) cylinder(r=lager_r*0.75, h=lager_l);
                translate([0,0,st_h-lager_r-4]) cylinder(r=hals_r, h=0.01);
            }
        }
        // Kabelkanal
        translate([0,0,-1]) cylinder(r=manschette_i, h=manschette_h+1);
        translate([0,0,manschette_h-0.01]) cylinder(r1=manschette_i, r2=bohrung_r, h=6);
        cylinder(r=bohrung_r, h=st_h);
        translate([0,0,st_h-4]) cylinder(r=4.2, h=lager_r+5);
        // Auslass-Schlitze knapp unter dem Riegel
        for (a=[45,135,225,315]) rotate([0,0,a])
            translate([0, -schlitz/2, manschette_h+9]) cube([hals_r+1, schlitz, st_h-lager_r-manschette_h-14]);
        // Flansch-Schrauben (2 pro Halbschale)
        for (p=flansch_pos) translate([p[0],p[1],-1]) cylinder(d=ins_d, h=ins_t+1);   // ruthex M3
        // Rastkerben (3 Stellungen: -15°, 0°, +15°)
        for (a=[-kippen, 0, kippen]) translate([0,0,st_h]) rotate([a,0,0])
            translate([-lager_l/2-0.1, 0, lager_r]) rotate([0,90,0]) cylinder(r=0.5, h=4.1, $fn=16);
        // Passstift-Löcher (quer zur Teilung y = 0)
        for (x=[15.5,-15.5]) translate([x, -3, flansch_t/2])
            rotate([-90,0,0]) cylinder(d=stift_d, h=6, $fn=16);
    }
}

module staender_halb(seite) {   // seite: -1 vorne, +1 hinten (Teilung y = 0)
    intersection() {
        staender_voll();
        translate([-50, seite<0 ? -50 : 0, -1]) cube([100, 50, 100]);
    }
}

// =====================================================================
//  FUSS
// =====================================================================
module fuss_wanne_teil() {
    difference() {
        union() {
            difference() {
                linear_extrude(wanne_h) rr2d(fuss_l, fuss_b, fuss_r);
                translate([0,0,boden]) linear_extrude(wanne_h) rr2d(fuss_l-2*wand, fuss_b-2*wand, fuss_r-wand);
            }
            intersection() {
                linear_extrude(wanne_h) rr2d(fuss_l-0.1, fuss_b-0.1, fuss_r);
                union() {
                    // SCD41-Schienen (Platine liegt kopfüber, Stifte nach oben)
                    scd_halter(boden);
                    // Eckwinkel ENV III (Seiten bleiben frei für Stecker)
                    translate([env_pos[0], env_pos[1], 0]) eckwinkel(env_dim[0], env_dim[1], boden+3);
                    // Platine B: Eckwinkel + Auflagen 3 mm über dem Boden (Platz für Lötstellen unten)
                    translate([plB_pos[0], plB_pos[1], 0]) {
                        eckwinkel(plB[0], plB[1], boden+3+1.6+1);
                        for (mx=[-1,1], my=[-1,1]) translate([mx*(plB[0]/2-1.5), my*(plB[1]/2-1.5), 0]) cube([3, 3, 2*(boden+3)], center=true);
                    }
                    // USB-C-Breakout: 2 Sockel mit ruthex M3, Board liegt mit der Buchsenkante an der Rückwand
                    for (sx=[-1,1]) translate([usbc_x+sx*usbc_loch_a/2, fuss_b/2-wand-usbc_loch_r, 0]) cylinder(d=8, h=boden+usbc_sockel);
                }
            }
        }
        // Schlitze vorne (vor ENV III), links, hinten
        translate([0, -fuss_b/2+wand/2, 0]) schlitzreihe(-38, -18, boden+2, wanne_h-3, wand+1, schlitz_v, steg_v);
        for (y=[-16 : schlitz+steg : 10]) translate([-fuss_l/2-1, y, boden+2]) cube([8, schlitz, wanne_h-boden-5]);
        translate([0,  fuss_b/2-wand/2, 0]) schlitzreihe(-24, -6, boden+2, wanne_h-3, wand+1);
        // USB-C-Buchse: Durchbruch in der Rückwand + aussen 1 mm Senkung für den Stecker
        usbc_z = boden + usbc_sockel + 1.6 + 1.65;   // Buchsenmitte (Board 1.6, Buchse ~3.3 hoch)
        translate([usbc_x, fuss_b/2-wand-0.5, usbc_z]) {
            translate([-4.8, 0, -1.95]) cube([9.6, wand+2, 3.9]);
            translate([-6.5, wand+0.5-1.0, -3.75]) cube([13, 2, 7.5]);
        }
        // ruthex-Löcher in den USB-Sockeln
        for (sx=[-1,1]) translate([usbc_x+sx*usbc_loch_a/2, fuss_b/2-wand-usbc_loch_r, boden+usbc_sockel-ins_t]) cylinder(d=ins_d, h=ins_t+0.01);
        // Schraublöcher von unten, angesenkt (M3×8 Senkkopf in die Einsätze der Deckel-Dome)
        for (p=dome_pos) translate([p[0], p[1], -0.01]) {
            cylinder(d=m3_durch, h=boden+1);
            cylinder(d1=m3_senk, d2=m3_durch, h=(m3_senk-m3_durch)/2);
        }
        // Gummifüsse: einfach aufkleben (keine Vertiefung → keine Brücke beim Druck)
    }
}

// SCD41-Halter: zwei Schienen, Platine liegt kopfüber darauf (Sensor unten,
// Stiftreihe genau unter der Ständermitte, Platine zeigt nach hinten)
scd_pcb_z = scd_luft + scd_sensor_h;   // Unterkante Platine ab Boden
module scd_halter(z0) {
    y0 = -scd_stift_rand + scd_dy; y1 = y0 + scd_l;
    for (m=[0,1]) mirror([m,0,0]) translate([0,0,z0]) {
        // Auflage (1 mm unter die Platine) + Führung aussen
        translate([scd_b/2-1, y0, 0]) cube([2.6+tol, scd_l, scd_pcb_z]);
        translate([scd_b/2+tol, y0, 0]) cube([1.6, scd_l, scd_pcb_z+scd_pcb+0.5]);
        // Anschlag hinten
        translate([scd_b/2-3, y1+tol, 0]) cube([4.6+tol, 1.5, scd_pcb_z+scd_pcb+0.5]);
    }
}

module eckwinkel(l, b, h) {
    for (mx=[0,1], my=[0,1]) mirror([mx,0,0]) mirror([0,my,0])
        translate([l/2+tol, b/2+tol, 0]) difference() {
            translate([-6, -6, 0]) cube([7.2, 7.2, h]);
            translate([-7, -7, -1]) cube([7, 7, h+2]);
        }
}

module fuss_deckel_teil() {   // in Einbaulage modelliert (Oberseite z = deckel_t)
    difference() {
        union() {
            linear_extrude(deckel_t) rr2d(fuss_l, fuss_b, fuss_r);
            // Zentrierlippe
            translate([0,0,-2]) linear_extrude(2) difference() {
                rr2d(fuss_l-2*wand-2*spiel_lippe, fuss_b-2*wand-2*spiel_lippe, fuss_r-wand-spiel_lippe);
                rr2d(fuss_l-2*wand-2*spiel_lippe-2.4, fuss_b-2*wand-2*spiel_lippe-2.4, fuss_r-wand-spiel_lippe-1.2);
            }
            // Niederhalter Platine B (2 Stifte auf die Ecken)
            for (m=[-1,1]) translate([plB_pos[0]+m*(plB[0]/2-1.5)-1, plB_pos[1]+m*(plB[1]/2-1.5)-1, -(wanne_h-boden-3-1.6-0.2)])
                cube([2, 2, wanne_h-boden-3-1.6-0.2]);
            // Niederhalter SCD41 (drückt Platine auf die Schienen)
            for (x=[-scd_b/2+2, scd_b/2-2]) translate([x-1, scd_l-scd_stift_rand+scd_dy-6, -(wanne_h-boden-scd_pcb_z-scd_pcb-0.2)])
                cube([2, 4, wanne_h-boden-scd_pcb_z-scd_pcb-0.2]);
            // Dome nach unten – auf Wanneninnenkontur (minus Spiel) zugeschnitten
            intersection() {
                for (p=dome_pos) translate([p[0], p[1], -(wanne_h-boden)+dome_luft]) cylinder(d=dome_d, h=wanne_h-boden-dome_luft);   // Luft zum Boden (Wulst)
                // Innenkontur minus Spiel, unten 1 mm Einführschräge
                hull() {
                    translate([0,0,-(wanne_h-boden)]) linear_extrude(0.01)
                        rr2d(fuss_l-2*wand-2*spiel_lang-2, fuss_b-2*wand-2*spiel_lang-2, fuss_r-wand-spiel_lang-1);
                    translate([0,0,-(wanne_h-boden)+1]) linear_extrude(wanne_h)
                        rr2d(fuss_l-2*wand-2*spiel_lang, fuss_b-2*wand-2*spiel_lang, fuss_r-wand-spiel_lang);
                }
            }
        }
        // Öffnung unter der Manschette
        translate([0,0,-1]) cylinder(r=manschette_i, h=deckel_t+2);
        // Flansch-Schrauben (Kopf liegt unten im Fuss)
        for (p=flansch_pos) translate([p[0],p[1],-1]) {
            cylinder(d=m3_durch, h=deckel_t+2);
            translate([0,0,1-0.01]) cylinder(d1=m3_senk, d2=m3_durch, h=(m3_senk-m3_durch)/2);   // Senkung M3 (Kopf unten)
            translate([0,0,1+deckel_t-senk_ins[1]]) cylinder(d=senk_ins[0], h=1);   // v2.2: Senkung oben für den Einsatz-Wulst im Flansch
        }
        // Schlitze über ENV III
        for (x=[env_pos[0]-env_dim[0]/2+3 : schlitz+steg : env_pos[0]+env_dim[0]/2-3-schlitz])
            translate([x, env_pos[1]-env_dim[1]/2+4, -1]) cube([schlitz, env_dim[1]-8, deckel_t+2]);
        // Schraubkerne
        for (p=dome_pos) translate([p[0], p[1], -(wanne_h-boden)+dome_luft-0.01])
            cylinder(d=ins_d, h=ins_t);   // ruthex M3 von unten
    }
}

// =====================================================================
//  PASSTEST
// =====================================================================
module passtest_teil() {   // bereits in Drucklage
    // Atom-Fenster: Front liegt auf dem Bett, Tasche nach oben
    ab = atom_b+2*tol; ah = atom_h+2*tol;
    difference() {
        translate([-ab/2-2, -ah/2-2, 0]) cube([ab+4, ah+4, wand+6]);
        translate([-ab/2, -ah/2, wand]) cube([ab, ah, 10]);
        translate([-atom_b/2+atom_lippe, -atom_h/2+atom_lippe, -1]) cube([atom_b-2*atom_lippe, atom_h-2*atom_lippe, wand+2]);
    }
    // SCD41-Schienen (vorderes Stück)
    translate([ab/2+20, -6, 0]) intersection() {
        union() { translate([-13, -scd_stift_rand-1, 0]) cube([26, 12, 2]); scd_halter(2); }
        translate([-20, -scd_stift_rand-1, -1]) cube([40, 12, 30]);
    }
}

// =====================================================================
//  AUSGABE
// =====================================================================
module zusammenbau() {
    color("#E9E7E1") fuss_wanne_teil();
    color("#D3D1C7") translate([0,0,wanne_h]) fuss_deckel_teil();
    translate([0,0,wanne_h+deckel_t]) {
        color("#B4B2A9") staender_halb(-1);
        color("#C9C7BE") staender_halb(1);
        translate([0,0,st_h]) rotate([neigung,0,0]) translate([-achse_x, -lager_y, 0]) {
            color("#E9E7E1") riegel_vorne_teil();
            color("#DAD8D0") riegel_hinten_teil();
        }
    }
}

if (teil == "zusammenbau")      zusammenbau();
if (teil == "fuss_wanne")       fuss_wanne_teil();
if (teil == "fuss_deckel")      rotate([180,0,0]) translate([0,0,-deckel_t]) fuss_deckel_teil();
if (teil == "staender_vorne")   staender_halb(-1);   // stehend drucken (Flansch unten)
if (teil == "staender_hinten")  staender_halb(1);    // stehend drucken (Flansch unten)
if (teil == "riegel_vorne")     translate([0,0,riegel_t/2]) rotate([ 90,0,0]) riegel_vorne_teil();
if (teil == "riegel_hinten")    translate([0,0,riegel_t/2]) rotate([-90,0,0]) riegel_hinten_teil();
if (teil == "passtest")         passtest_teil();

echo(str("Riegel: ", riegel_l, " x ", riegel_t, " x ", riegel_h, " mm"));
echo(str("Gesamthöhe: ", wanne_h+deckel_t+st_h+riegel_z1, " mm"));
