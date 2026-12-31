// Nova (Muse Spark 1.3), written at the request of BL08FR.
// Date: December 30, 2026 (inclined face + top button revision).
// Radin Zen Boiler - modular common case, transmitter + receiver.
// One wedge body, two interchangeable inclined front faces.
// Decisions of December 30, 2026 (BL08FR):
//   - Inclined front face, so the LCD reads well on furniture;
//     the single push-button sits on the flat TOP deck of the
//     receiver lid, so pressing it pushes the box DOWN onto its
//     feet instead of sliding it backwards. Anti-slip foot
//     recesses underneath (12 mm rubber pads, or print "feet"
//     in TPU). No tactile switch on a board: soldering, support
//     and alignment were rejected; a standard 12 mm panel
//     push-button with a nut is used instead.
//   - MAX31865 module size from the AliExpress listing capture:
//     28.3 x 25.6 mm, 2.10 EUR. Cradles below are sized for that
//     module plus an explicit tolerance. The real modules of
//     BL08FR still have to be measured before tightening this.
//   - Material is free choice (PETG / PLA / ABS): indoor use,
//     no direct sunlight. PETG near the boiler stays sensible.
// PROTOTYPE: not yet printed. Print one body + both faces +
// both lids empty first and check every opening against the
// real board, LCD, button and MAX31865 module.

// ---- Identifiable dimensions (mm) ----
body_w = 115; body_d = 85; body_h = 52; wall = 2.8;
face_t = 3; lid_t = 3;
face_angle = 25;        // degrees from vertical, top recessed
face_bottom_z = 10;     // inclined face starts above front lip
face_top_y = (body_h - face_bottom_z) * tan(face_angle); // ~19.6
face_len = (body_h - face_bottom_z) / cos(face_angle);   // ~46.3
lid_front_y = 16;       // lid overlaps the top of the slope
lcd_win_w = 72; lcd_win_h = 25;       // window, LCD frame behind
button_hole_d = 12;                   // standard panel push-button
button_on_top = true;   // receiver: button in the top lid
// MAX31865 (AliExpress capture 28.3 x 25.6 mm) + tolerance:
max31865_w = 28.3; max31865_d = 25.6;
max_tol = 0.8;          // clearance on EACH side, adjust after
                        // measuring the real modules
max_modules = 2;        // 1 = boiler only, 2 = boiler + tank
usb_w = 16; usb_h = 10;               // generous micro-USB opening
dc_d = 14;                            // generous DC jack opening
// Wemos D1 R2 board (68.6 x 53.4 mm), connector edge against
// the left wall so micro-USB and DC jack face their openings.
board_x = wall + 1.2; board_y = 16;
board_w = 68.6; board_d = 53.4; board_z = wall + 5;
usb_center_y = board_y + 24; dc_center_y = board_y + 8;
foot_pad_d = 12;                      // rubber pad / TPU foot
part = "body"; // "body" | "face_receiver" | "face_transmitter"
               // | "lid_receiver" | "lid" | "feet"
               // | "assembly_receiver" (preview only)

module box(x,y,z,dx,dy,dz) translate([x,y,z]) cube([dx,dy,dz]);

// Wedge side wall: hull of small cubes at the profile corners
// (profile in the YZ plane, thickness along X).
module side_wall(x) hull() {
  box(x,0,0, wall,2,2);
  box(x,body_d-2,0, wall,2,2);
  box(x,body_d-2,body_h-2, wall,2,2);
  box(x,face_top_y,body_h-2, wall,2,2);
  box(x,0,face_bottom_z, wall,2,2);
}

module body() {
  difference() {
    union() {
      box(0,0,0, body_w, body_d, wall);            // floor
      side_wall(0); side_wall(body_w-wall);        // wedge sides
      box(0,body_d-wall,0, body_w, wall, body_h);  // back
      box(0,0,0, body_w, wall, face_bottom_z+4);   // front lip
      // inclined-face support rails inside both side walls
      for (x=[wall, body_w-wall-3])
        translate([x,1,face_bottom_z]) rotate([-face_angle,0,0])
          box(0,0,0, 3,3,face_len-2);
      // board cradle: connector edge at the left wall, rails
      // on the other three sides, 5 mm standoff height
      box(board_x,board_y-3,wall, board_w,3,5);
      box(board_x,board_y+board_d,wall, board_w,3,5);
      box(board_x+board_w,board_y,wall, 3,board_d,5);
      for (x=[board_x+8,board_x+board_w-8], y=[board_y+8,board_y+board_d-8])
        translate([x,y,wall]) cylinder(h=5,r=3,$fn=20);
      // lid screw posts, M3 self-tapping, 2.6 mm pilot;
      // front pair under the top deck, behind the slope
      // front-left post moved right of the board (x=80): at x=7
      // it blocked the DC jack opening and the board itself
      for (xy=[[80,26],[body_w-7,26],[7,body_d-7],[body_w-7,body_d-7]])
        translate([xy[0],xy[1],wall]) cylinder(h=body_h-wall, r=4.5, $fn=24);
    }
    // side openings: micro-USB + DC jack (power choice is the
    // builder's: 5 V phone charger on micro-USB, or a jack
    // adapter of a voltage suited to THEIR board clone)
    translate([-1,usb_center_y-usb_w/2,board_z])
      cube([wall+2,usb_w,usb_h]);
    translate([-1,dc_center_y,board_z+5]) rotate([0,90,0])
      cylinder(h=wall+2, r=dc_d/2, $fn=28);
    // low side vents (boiler side), none on top (dust)
    for (i=[0:5]) translate([body_w-wall-1,18+i*9,10])
      cube([wall+2,5,16]);
    for (xy=[[80,26],[body_w-7,26],[7,body_d-7],[body_w-7,body_d-7]])
      translate([xy[0],xy[1],body_h-14]) cylinder(h=15, r=1.3, $fn=16);
    // wall-mount keyholes in the back
    for (x=[30,body_w-30]) {
      translate([x,body_d-wall-1,34]) rotate([90,0,0])
        cylinder(h=wall+2,r=3,$fn=20);
      translate([x-1.6,body_d-wall-1,34]) cube([3.2,wall+2,9]);
    }
    // anti-slip foot recesses under the floor (12 mm pads):
    // with the button on top, pressing down + pads = no sliding
    for (x=[14,body_w-14], y=[14,body_d-14])
      translate([x,y,-1]) cylinder(h=2, r=foot_pad_d/2+0.4, $fn=24);
  }
}

// Inclined face, modelled flat for printing (face_len tall).
// Local origin: bottom-left of the slope. LCD window and
// buzzer grille on the receiver; NO button here by default
// (button_on_top), the button lives in lid_receiver.
module face_receiver() {
  difference() {
    union() {
      box(0,0,0, body_w, face_t, face_len);
      // LCD standoffs behind the window (board 80 x 36)
      for (x=[body_w/2-36,body_w/2+36], z=[9,40])
        translate([x,face_t,z]) rotate([90,0,0])
          cylinder(h=6,r=3,$fn=16);
      // buzzer cradle rails (HW-508 envelope 28 x 17)
      box(8,face_t,2, 3,14,12); box(36,face_t,2, 3,14,12);
    }
    // LCD window, centred, upper part of the slope
    translate([body_w/2-lcd_win_w/2,-1,14])
      cube([lcd_win_w,face_t+2,lcd_win_h]);
    // buzzer grille, low left of the slope
    for (i=[0:3], j=[0:1])
      translate([14+i*6,-1,4+j*6]) rotate([90,0,0])
        cylinder(h=face_t+2, r=1.6, $fn=12);
    // optional face button, only if button_on_top is false
    if (!button_on_top)
      translate([body_w-24,-1,8]) rotate([90,0,0])
        cylinder(h=face_t+2, r=button_hole_d/2, $fn=28);
  }
}

// Transmitter face: blank slope, one or two MAX31865 cradles
// on its back. Cradle inner size = module + 2*max_tol.
module face_transmitter() {
  inner_w = max31865_w + 2*max_tol;   // 29.9 with defaults
  inner_d = max31865_d + 2*max_tol;   // 27.2 along the slope
  rail = 2.4; cradle_depth = 9;       // module thickness assumed
  cradle_xs = (max_modules == 1)
    ? [body_w/2 - (inner_w + 2*rail)/2]
    : [10, body_w - 10 - (inner_w + 2*rail)];
  difference() {
    union() {
      box(0,0,0, body_w, face_t, face_len);   // full blank face
      for (cx = cradle_xs) {
        // slide-in side rails + bottom stop
        box(cx,face_t,7, rail,cradle_depth,inner_d);
        box(cx+rail+inner_w,face_t,7, rail,cradle_depth,inner_d);
        box(cx,face_t,5, inner_w+2*rail,cradle_depth,2.4);
        // flexible retaining tab at the top of the cradle
        box(cx+(inner_w+2*rail)/2-5,face_t,7+inner_d-2, 10,3,7);
      }
    }
    // probe cable exit(s) at the bottom, strain-relief slot
    for (cx = cradle_xs) {
      ex = cx + (inner_w+2*rail)/2 - 6;
      translate([ex,-1,-1]) cube([12,face_t+2,8]);
      translate([ex+4,-1,7]) cube([4,face_t+2,5]);
    }
  }
}

// Top lid, local origin at its front-left corner.
// Receiver version carries the 12 mm panel button: pressing
// straight down on the deck, box held by its anti-slip feet.
module lid(with_button) {
  lid_d = body_d - lid_front_y;      // 69
  difference() {
    box(0,0,0, body_w, lid_d, lid_t);
    for (xy=[[80,26-lid_front_y],[body_w-7,26-lid_front_y],
             [7,body_d-7-lid_front_y],[body_w-7,body_d-7-lid_front_y]])
      translate([xy[0],xy[1],-1]) cylinder(h=lid_t+2, r=1.7, $fn=16);
    if (with_button) {
      // 12 mm panel button, front-right of the deck
      translate([body_w-28,18,-1])
        cylinder(h=lid_t+2, r=button_hole_d/2, $fn=32);
      // nut clearance is under the lid (button body + nut);
      // shallow anti-slip grooves around the button / palm rest
      for (i=[0:4])
        translate([body_w-58+i*5,6,lid_t-0.6]) cube([2.2,26,1]);
      for (i=[0:4])
        translate([18+i*9,8,lid_t-0.6]) cube([3,22,1]);
    }
  }
}

// Optional TPU feet, if no rubber pads at hand.
module feet() {
  for (i=[0:3])
    translate([i*18,0,0]) cylinder(h=2, r=foot_pad_d/2, $fn=28);
}

if (part=="body") body();
else if (part=="face_receiver") face_receiver();
else if (part=="face_transmitter") face_transmitter();
else if (part=="lid_receiver") lid(true);
else if (part=="lid") lid(false);
else if (part=="feet") feet();
else if (part=="assembly_receiver") {
  body();
  translate([0,0,face_bottom_z]) rotate([-face_angle,0,0])
    face_receiver();
  translate([0,lid_front_y,body_h]) lid(true);
}
