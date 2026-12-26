// HC-SR04 "robot eyes" faceplate. Open in OpenSCAD, render (F6), export STL.
$fn = 60;

difference() {
    union() {
        translate([-25, 0, 0]) cube([50, 26, 3]);        // face
        translate([-25, 0, 0]) cube([50, 3, 20]);        // foot: stick to turret with foam tape
        for (x = [-13, 13]) translate([x, 14, 0]) cylinder(d = 20, h = 6);  // eye rims
    }
    for (x = [-13, 13]) translate([x, 14, -1]) cylinder(d = 16.6, h = 10);  // sensor cans
}
