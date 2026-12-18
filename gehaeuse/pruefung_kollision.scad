// Kollisionsprüfung v2.2 (Riegelkoordinaten: z=0 Lagerachse; Fuss in Weltkoordinaten)
include </home/claude/wetterstation/wetterstation.scad>
teil = "";
a = ""; b = ""; n = 0; e = 0.001; dy = 0;
sz = stecker_z;
module st_im_riegel() translate([achse_x, lager_y, 0]) rotate([-n,0,0]) translate([0,0,-st_h]) staender_voll();
module zapfen_zyl() translate([achse_x-lager_l/2-1, lager_y, 0]) rotate([0,90,0]) cylinder(r=lager_r+0.01, h=lager_l+2);
module teil(t) {
  // ---------- Kopf ----------
  if (t=="r_v") riegel_vorne_teil();
  if (t=="r_h") translate([0,e,0]) riegel_hinten_teil();
  if (t=="r_h_weg") translate([0,dy+e,0]) riegel_hinten_teil();
  if (t=="st_aussen") difference() { st_im_riegel(); zapfen_zyl(); }
  if (t=="atom") translate([atom_x0+e, yvi+e, atom_z0+e]) cube([atom_b-2*e, atom_t-0.3, atom_h-2*e]);
  if (t=="grove") translate([atom_x1+e, atom_y1-4.8, sz-5]) cube([10, 4.6, 10]);                 // Grove-Stecker am Atom
  if (t=="grove_kabel") translate([atom_x1+10, atom_y1-4.8, sz-3]) cube([plA_x0-atom_x1-10-1, 4.6, 6]);   // Kabelbogen bis 1 mm vor Platine A
  if (t=="scd_pins") for (z=[atom_z0+3, atom_z0+18]) translate([3, atom_y1+e, z]) cube([15, 11, 2.7]);
  if (t=="sgp") translate([sgp_x0, sgp_y0+e, sgp_z0]) hull() for (x=[3.5, unit_b-3.5], z=[3.5, unit_b-3.5]) translate([x,0,z]) rotate([-90,0,0]) cylinder(r=3.5-e, h=unit_t-2*e);
  if (t=="sgp_st") translate([sgp_x0-11, sgp_y0+1.5, sgp_z0+7]) cube([11, 5, 10]);
  if (t=="dl") translate([dl_x0+e, dl_y0+e, dl_z0+e]) cube([unit_l-2*e, unit_b-2*e, unit_t-2*e]);
  if (t=="dl_st") translate([dl_x0-11, dl_y0+7, dl_z0+1.5]) cube([11, 10, 5]);
  if (t=="plA") translate([plA_x0+e, -plA[0]/2, plA_z0+e]) cube([plA_t-2*e, plA[0], plA[1]-2*e]);   // quer, 30 × 18
  if (t=="plA_loet") translate([plA_x0-1.5, -plA[0]/2+3, plA_z0+1]) cube([1.5-e, plA[0]-6, plA[1]-2]);   // Lötstellen Richtung Atom
  // Dupont-Stecker an der Kante Richtung SGP30 (vorne): Stifte 2.5 + Gehäuse 14 + Adernbogen 3, 4 Pole
  if (t=="dupont") translate([plA_x0+plA_t+e, -plA[0]/2+1.2, plA_z0+4]) cube([2.5+14+3, 10.5, 2.6]);
  if (t=="dupont_hoch") translate([plA_x0+plA_t+e, -plA[0]/2+1.2, plA_z0+plA[1]-5]) cube([2.5+14+3, 10.5, 2.6]);
  if (t=="dupont_hinten") translate([plA_x0+plA_t+e, plA[0]/2-11.7, plA_z0+8]) cube([2.5+14+3, 10.5, 2.6]);
  if (t=="dupont_hinten_unten") translate([plA_x0+plA_t+e, plA[0]/2-11.7, plA_z0+1.2]) cube([2.5+14+3, 10.5, 2.6]);
  if (t=="dupont_hinten_oben") translate([plA_x0+plA_t+e, plA[0]/2-11.7, plA_z0+plA[1]-3.8]) cube([2.5+14+3, 10.5, 2.6]);
  if (t=="adern_st") translate([achse_x-3.5, lager_y-2, block_z1+e]) cube([7, 4, 8]);   // 5 Adern aus dem Ständer nach oben
  if (t=="schr_kopf") for (s=schrauben) translate([s[0], riegel_t/2+0.01, s[1]]) rotate([90,0,0]) cylinder(d=2.0, h=16);   // M3×16 Kern
  // ---------- Fuss (Welt) ----------
  if (t=="wanne") fuss_wanne_teil();
  if (t=="deckel") translate([0,0,wanne_h+e]) fuss_deckel_teil();
  if (t=="st_l") translate([0,0,wanne_h+deckel_t+e]) staender_halb(-1);
  if (t=="st_r") translate([0,e,wanne_h+deckel_t+e]) staender_halb(1);
  if (t=="env") translate([env_pos[0]-env_dim[0]/2+e, env_pos[1]-env_dim[1]/2+e, boden+e]) cube([env_dim[0]-2*e, env_dim[1]-2*e, unit_t]);
  if (t=="scd") translate([-scd_b/2+e, -scd_stift_rand+scd_dy+e, boden+scd_pcb_z+e]) cube([scd_b-2*e, scd_l-2*e, scd_pcb]);
  if (t=="scdsens") translate([-5, 1+scd_dy, boden+scd_luft]) cube([10, 10, scd_sensor_h]);
  if (t=="scd_stecker") translate([-5.1, -1.25+scd_dy, boden+scd_pcb_z+scd_pcb+e]) cube([10.2, 2.5, scd_h-scd_sensor_h-scd_pcb]);
  if (t=="plB") translate([plB_pos[0]-plB[0]/2+e, plB_pos[1]-plB[1]/2+e, boden+3+e]) cube([plB[0]-2*e, plB[1]-2*e, 1.6]);
  if (t=="plB_loet") translate([plB_pos[0]-plB[0]/2+3.5, plB_pos[1]-plB[1]/2+3.5, boden+1]) cube([plB[0]-7, plB[1]-7, 2-e]);
  if (t=="plB_kabel") translate([plB_pos[0]-plB[0]/2+3.5, plB_pos[1]-plB[1]/2+3.5, boden+3+1.6+e]) cube([plB[0]-7, plB[1]-7, 5]);
  if (t=="usb") translate([usbc_x-usbc_l/2+e, fuss_b/2-wand-usbc_b+e, boden+usbc_sockel+e]) cube([usbc_l-2*e, usbc_b-2*e, 1.6]);
  if (t=="usb_buchse") translate([usbc_x-4.47, fuss_b/2-wand-2.6, boden+usbc_sockel+1.6+e]) cube([8.94, 2.6+usbc_ueber-0.6, 3.26]);
  if (t=="usb_stecker") translate([usbc_x-6, fuss_b/2-1.0+e, boden+usbc_sockel+1.6+1.65-3.25]) cube([12, 20, 6.5]);   // Stecker-Hülle aussen
  if (t=="schr_wanne") for (p=dome_pos) translate([p[0], p[1], 0.01]) cylinder(d=2.0, h=8);
  if (t=="schr_flansch") for (p=flansch_pos) translate([p[0], p[1], wanne_h+0.01]) cylinder(d=2.0, h=8);
  if (t=="schr_usb") for (sx=[-1,1]) translate([usbc_x+sx*usbc_loch_a/2, fuss_b/2-wand-usbc_loch_r, boden+usbc_sockel+1.6-8]) cylinder(d=2.0, h=8);
}
intersection() { teil(a); teil(b); }
