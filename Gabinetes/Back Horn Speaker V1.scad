$fa = 1;//minimum angle for a fragment
$fs = 0.4;//minimum size of a fragment
polyRoundFn=5;// number of data points per curve in all rounding functions.  A larger number improves smoothness but slows down rendering.  A large number will also increase the size of the STL file.

include <Round-Anything-Master/polyround.scad>
/*
A script to generate a customisable back horn speaker enclosure.

The shape of the waveguide is a close copy of guppyk2's 4" back horn V2 design (https://www.thingiverse.com/thing:4750820).

Chris Hill, January 2022.
License 
Creative Commons License
This work is licensed under a
Creative Commons (4.0 International License)
Attribution-NonCommercial
✖ | Sharing without ATTRIBUTION
✔ | Remix Culture allowed
✖ | Commercial Use
✖ | Free Cultural Works
✖ | Meets Open Definition

*/

/* [Program Options] */
make_waveguide=true;
make_mounting_holes=true;// include mounting holes in waveguide.  Applies only to the waveguide.  The only reason to set this to 'false' would be to speed up rendering, until the final render, when this should be set to 'true'.
make_left_side=true;
make_right_side=true;
make_back_plate=true;
make_test_piece=false;// Generates a test piece to check nut and bolt sizes.
//Display option - experimental: See 'module display' to tailor the display cutout for your chosen display.
make_display_test=false;// Generates a test piece to check display mounting dimensions.
display="none";//"none":"left":"right":"battery":"speaker":"front".  Defines location of display panel cutout.

/* [Enclosure options] */
/* These options are reasonable defaults.  If you wish to tailor them for your enclosure, set them in the driver-specific parameters below, but note that you will see a warning in the console output that a variable was assigned and then overwritten.  This is not a problem, but the warning can be avoided if you comment out the corresponding options in this section.
*/
corner_rad=5;//radius of outer corners of waveguide and side panels
//M4 nuts:3.2mm thick x 7mm across flats
//M3 nuts:2.4mm thick x 5.5mm across flats
//M2.5 nuts:2mm thick x 5mm across flats
//M2 nuts:1.6mm thick x 4mm across flats
nut_thickness=2.5;//'thickness' of nut slots.  M3 nut is 2.4mm, so provide some clearance for printing inaccuracy.
nut_AF=5.7;//'Across Flats' dimension of nut slot.  M3 nut is 5.5mm, so provide some clearance for printing inaccuracy.
//omit_nut_slots="none";//"none":"sides":"back":"all".  Omit nut slots if, for instance, the enclosure is very small and you wish to use self-tapping screws instead.
side_recess=1.5;//amount that sides are recessed into waveguide.  This is in addition to defined side thickness.
wave_fillet=1.5;//set a value (e.g. 1.5) to fillet the top and bottom edges of the waveguide.  Keep this to less than or equal to 'side_recess' to ensure that the side panels grip the waveguide firmly.
//side_thickness=5;//Thickness of side panels.
//side_fillet=2;// amount of fillet on outer edges of side panels.
//screw_diam_sides=3.3;//diameter of bolt holes for the side panels.  For M3 bolts, a diameter of 3.3mm should give a little clearance such that nuts in the nut slots should be used.
//screw_diam_back=3.3;//diameter of the bolt holes for the back plate.  This allows different sized bolts/screws to be used for each part, e.g. small self-tapping screws for the sides, and nut+bolt fizings for the back plate.
//extra_elec_depth=0;//specify an amount to extend the depth of the electronics cavity.  This is achieved by moving the cavity wall further into the driver cavity.  Remember that you can use the ECHO statements in the colsole window to check the resulting cavity dimensions.

/* [Driver-specific parameters] */


//3" Mono full range example
num_drivers=1;
//Use example enclosure dimensions:
width=190;
depth=120;
height=100;//leaves 90mm between two 5mm side panels. Speaker=80.5 square

//Driver 1 Dayton DMA80
mounting_holes_pcd_1=95.5;//as given in spec sheet
mounting_holes_rad_1=1.55;// spec sheet gives 3.8mm diameter. 1.5mm radius=use M3 bolts.
num_mounting_holes_1=4;
rot_mounting_holes_1=0;//Use this parameter to rotate the mounting hole pattern around the speaker cutout.
speaker_hole_diam_1=75;//spec sheet gives 74.5mm. 75mm gives clearance
driver1_fraction=0.5;
omit_nut_slots="none";
side_thickness=5;
side_fillet=2;
screw_diam_sides=3.3;//Clearance for M3 bolts
screw_diam_back=3.3;
extra_elec_depth=10;//sized to accommodate an AI-Thinker ESP32 audio kit board and a generous battery pack


/*
//Mono 2-way example
num_drivers=2;
//Use example enclosure dimensions:
width=250;
depth=140;
height=130;//leaves 120mm between two 5mm side panels. Woofer=116.5 square

//Driver 1 Dayton ND25FA-4
mounting_holes_pcd_1=56;//as given in spec sheet
mounting_holes_rad_1=2.1;// spec sheet gives 3.3mm diameter. 1.5mm radius=use M3 bolts.
num_mounting_holes_1=4;
rot_mounting_holes_1=0;//Use this parameter to rotate the mounting hole pattern around the speaker cutout.
speaker_hole_diam_1=45;//spec sheet gives 40mm. 40.5mm gives clearance
driver1_fraction=0.20;

//Driver 2 Dayton DSA115-8
mounting_holes_pcd_2=107;//as given in spec sheet
mounting_holes_rad_2=2.2;// spec sheet gives 3.8mm diameter. 1.5mm radius=use M3 bolts.
num_mounting_holes_2=4;
rot_mounting_holes_2=0;//Use this parameter to rotate the mounting hole pattern around the speaker cutout.
speaker_hole_diam_2=93.6;//spec sheet gives 74.5mm. 75mm gives clearance
driver2_fraction=0.68;
omit_nut_slots="none";
side_thickness=5;
side_fillet=2;
screw_diam_sides=3.3;//Clearance for M3 bolts
screw_diam_back=3.3;
extra_elec_depth=20;//Plenty of room behind the tweeter, so electronics cavity sized to easily accommodate an AI-Thinker ESP32 audio kit board and a generous battery pack
*/

/*
//Stereo 1.5" full range example
num_drivers=2;
//Use example enclosure dimensions:
width=175;
depth=90;
height=68;//leaves 60mm between two 4mm side panels. Speaker=46 square

//Driver 1 Dayton DMA45
mounting_holes_pcd_1=50.2;//as given in spec sheet
mounting_holes_rad_1=1.55;// spec sheet gives 3.3mm diameter. 1.5mm radius=use M3 bolts.
num_mounting_holes_1=4;
rot_mounting_holes_1=0;//Use this parameter to rotate the mounting hole pattern around the speaker cutout.
speaker_hole_diam_1=40.5;//spec sheet gives 40mm. 40.5mm gives clearance
driver1_fraction=0.27;

//Driver 2 Dayton DMA45
mounting_holes_pcd_2=50.2;//as given in spec sheet
mounting_holes_rad_2=1.55;// spec sheet gives 3.3mm diameter. 1.5mm radius=use M3 bolts.
num_mounting_holes_2=4;
rot_mounting_holes_2=0;//Use this parameter to rotate the mounting hole pattern around the speaker cutout.
speaker_hole_diam_2=40.5;//spec sheet gives 40mm. 40.5mm gives clearance
driver2_fraction=0.73;
omit_nut_slots="sides";
side_thickness=4;
side_fillet=1.5;
screw_diam_sides=2.5;//Tight fit for 2.9mm (No.4) self-tapping screws.
screw_diam_back=3.3;//Clearance for M3 bolts
extra_elec_depth=0;//should fit (just!) a SqueezeAMP and a 2-cell battery pack
*/

/*
//40mm driver example.  N.B. - this is a very small enclosure, so nut slots would break through the walls of the waveguide, even when sized to suit M2 bolts.  Consider omitting the nut slots and using self-tapping screws that screw into the plastic instead.  Or omit the bolt holes altogether and glue the sides.
num_drivers=1;
width=90;
depth=60;
height=55;//leaves 45mm between two 5mm side panels. Speaker=80.5 square
mounting_holes_pcd_1=46.3;//as given in spec sheet
mounting_holes_rad_1=1.5;// spec sheet gives 3.8mm diameter. 1.5mm radius=use M3 bolts.
num_mounting_holes_1=4;
rot_mounting_holes_1=0;//Use this parameter to rotate the mounting hole pattern around the speaker cutout.
speaker_hole_diam_1=40.2;//spec sheet gives 74.5mm. 75mm gives clearance
driver1_fraction=0.5;
side_thickness=2;//Thickness of side panels.
side_fillet=1;// amount of fillet on outer edges of side panels.
screw_diam_sides=2;//Tight fit for 2.2mm (No.2) self-tapping screws.
screw_diam_back=0;//No screw holes in back plate - no room for anything in this tiny enclosure, so no point in a back plate. 
extra_elec_depth=-25;//Donate all of the electronics cavity to the driver cavity.
omit_nut_slots="all";
*/

/*
//Full size outline - not scaled.  This is the 'natural' size of the waveguide, as defined in 'waveguide_outline' below.  Would suit a 4" driver.
num_drivers=1;
width=225;
depth=150;
height=116;//leaves 106mm between two 5mm side panels, suitable for 4" driver.
mounting_holes_pcd_1=102.5;//as given in spec sheet
mounting_holes_rad_1=1.5;// 1.5mm radius=use M3 bolts.
num_mounting_holes_1=6;
rot_mounting_holes_1=30;//Use this parameter to rotate the mounting hole pattern around the speaker cutout.
speaker_hole_diam_1=90;//spec sheet gives 74.5mm. 75mm gives clearance
driver1_fraction=0.5;
omit_nut_slots="none";
side_thickness=5;
side_fillet=2;
screw_diam_sides=3.3;//Clearance for M3 bolts
screw_diam_back=3.3;
extra_elec_depth=0;
*/

/* [Hidden] */
scalex=width/225; //outline based on a natural width of 225mm
scaley=depth/150; //outline based on a natural depth of 150mm
wave_height=height-2*side_thickness;//height of waveguide section
screw_rad_sides=screw_diam_sides/2;//Bolt hole radius for the sides
screw_rad_back=screw_diam_back/2;//Bolt hole radius for the back plate

//Some calculations to help assess the chosen dimensions - see echo statements in console window.  The calculated dimensions are approximate.
//Electronics cavity dimensions
ec_width=scalex*53;
ec_depth=scaley*76+extra_elec_depth;
ec_height=wave_height;
echo(str("Electronics cavity approx. width/depth/height = ",ec_width,"mm x ",ec_depth,"mm x ",ec_height,"mm"));
//Driver cavity dimensions
dr_width=scalex*140;
dr_depth_wg=scaley*59;
dr_depth_el=scaley*59-extra_elec_depth;
dr_height=wave_height;
echo(str("Driver cavity approx. width/depth(to waveguide)/depth(to electronics cavity)/height = ",dr_width,"mm x ",dr_depth_wg,"/",dr_depth_el,"mm x ",dr_height,"mm"));

/* visualise individual components */
//polygon(polyRound(waveguide_outline));//use this to quickly assess any changes to the unscaled waveguide outline coordinates
//nut_slot(cone=true,rad=screw_rad_sides);//use this to visualise a nut slot
//display();//use this to visualise your model of a diaply opening

if(make_waveguide){
    difference(){
        scale([scalex,scaley,1])
        waveguide(fillet=wave_fillet);

        if(make_mounting_holes){

        if(num_drivers==1){
//driver mounting screw holes - mono
            translate([(147*driver1_fraction)*scalex,9*scaley,wave_height/2+side_thickness])
            rotate([90,0,0])
            mounting_holes(pcd=mounting_holes_pcd_1,rad=mounting_holes_rad_1,num=num_mounting_holes_1,rot=rot_mounting_holes_1);
        }else if(num_drivers==2){
//driver mounting screw holes - stereo
            translate([(147*driver1_fraction)*scalex,9*scaley,wave_height/2+side_thickness])
            rotate([90,0,0])
            mounting_holes(pcd=mounting_holes_pcd_1,rad=mounting_holes_rad_1,num=num_mounting_holes_1,rot=rot_mounting_holes_1);            
            translate([(147*driver2_fraction)*scalex,9*scaley,wave_height/2+side_thickness])
            rotate([90,0,0])
            mounting_holes(pcd=mounting_holes_pcd_2,rad=mounting_holes_rad_2,num=num_mounting_holes_2,rot=rot_mounting_holes_2);
        }        

        if(num_drivers==1){
//driver hole - mono
            translate([(147*driver1_fraction)*scalex,9*scaley,wave_height/2+side_thickness])
            rotate([90,0,0])
            cylinder(h=10*scaley,r=speaker_hole_diam_1/2);
        }else if(num_drivers==2){
//driver holes - stereo
            translate([(147*driver1_fraction)*scalex,9*scaley,wave_height/2+side_thickness])
            rotate([90,0,0])
            cylinder(h=10*scaley,r=speaker_hole_diam_1/2);
            translate([(147*driver2_fraction)*scalex,9*scaley,wave_height/2+side_thickness])
            rotate([90,0,0])
            cylinder(h=10*scaley,r=speaker_hole_diam_2/2);
        }
        
//make speaker wire hole(s)
            translate([15*scalex,80*scaley-extra_elec_depth,side_thickness+wave_height-7])
            rotate([90,0,0])
//to suit e.g. figure-8 cable, 3x3mm
//            linear_extrude(20)
//            hull(){
//                translate([0.5,0,0]) circle(1.5);
//                translate([-0.5,0,0]) circle(1.5);
//            }
//to suit round cable, 5mm OD
            cylinder(h=20,r=2.5);           
            if (num_drivers==2){
                translate([15*scalex,80*scaley-extra_elec_depth,side_thickness+7])
                rotate([90,0,0])
                cylinder(h=20,r=2.5);
            }
        }  
    
//make side panel screw holes and nut slots
        screw_holes(ht=wave_height+2*side_thickness,rad=screw_rad_sides,rad2=screw_rad_sides);

        if(omit_nut_slots=="all"){
        }else if(omit_nut_slots=="sides"){
        }else{
            translate([0,0,side_thickness+wave_height-6-nut_thickness]) nut_slots();
            translate([0,0,side_thickness+6]) nut_slots();
        }
 
// back plate screw holes
        translate([65*scalex,149*scaley,side_thickness+wave_height-0.2*wave_height])
        rotate([90,0,0])
        cylinder(h=20,r=screw_rad_back);
        translate([65*scalex,149*scaley,side_thickness+0.2*wave_height])
        rotate([90,0,0])
        cylinder(h=20,r=screw_rad_back);
        
//back plate nut slots
        if(omit_nut_slots=="all"){
        }else if(omit_nut_slots=="back"){
        }else{
            translate([65*scalex,139*scaley,side_thickness+wave_height-0.2*wave_height])
            rotate([90,0,0])
            rotate([0,0,180])
            nut_slot(cone=false,rad=screw_rad_back);
            translate([65*scalex,139*scaley,side_thickness+0.2*wave_height])
            rotate([90,0,0])
            rotate([0,0,180])
            nut_slot(cone=false,rad=screw_rad_back);
        }
        
//display
        if(display=="battery"){
//over battery compartment
        translate([9.99,110*scaley,wave_height/2+side_thickness-0.01])
        rotate([0,-90,0])
        display();
        }else if(display=="speaker"){
//over speaker cavity
        translate([9.99,35*scaley,wave_height/2+side_thickness-0.01])
        rotate([0,-90,0])
        display();
        }else if(display=="front"){
//in front panel
        translate([29*scalex,9.99,wave_height/2+side_thickness-0.01])
        rotate([90,90,0])
        display();
        }    
    }
}

if(make_left_side){
    color([0,1,0])
    difference(){
        scale([scalex,scaley,1])
        left_side();

//through holes
        screw_holes(ht=side_thickness+2,rad=screw_rad_sides,rad2=screw_rad_sides);

//socket cap heads - 3mm deep x 5.5mm diam
        screw_holes(ht=3,rad=5.5/2,rad2=5.5/2);

//countersunk heads - No.2 = 1.3mm deep x 4.3mm diam
//        screw_holes(ht=1.3,rad=4.3/2,rad2=screw_rad_sides);
//countersunk heads - No.4 = 1.7mm deep x 5.5mm diam
//        screw_holes(ht=1.7,rad=5.5/2,rad2=screw_rad_sides);

//display
        if(display=="left"){
            translate([(147/2)*scalex,40*scaley,9.99]) mirror([0,0,1]) display();
        }
    }
}

if(make_right_side){
    color([0,1,0])
    translate([0,0,wave_height+2*side_thickness])
    mirror([0,0,1])
    difference(){
        scale([scalex,scaley,1])
        left_side();
        
//through holes
        screw_holes(ht=side_thickness+2,rad=screw_rad_sides,rad2=screw_rad_sides);   

//socket cap heads - 3mm deep x 5.5mm diam
        screw_holes(ht=3,rad=5.5/2,rad2=5.5/2);

//countersunk heads - No.2 = 1.3mm deep x 4.3mm diam
//        screw_holes(ht=1.3,rad=4.3/2,rad2=screw_rad_sides);
//countersunk heads - No.4 = 1.7mm deep x 5.5mm diam
//        screw_holes(ht=1.7,rad=5.5/2,rad2=screw_rad_sides);

//display
        if(display=="right"){
            translate([(147/2)*scalex,40*scaley,9.99]) mirror([0,0,1]) display();
        }
    }
}

if(make_back_plate){
    color([1,0,0])
    difference(){
        back_plate();

        translate([65*scalex,150*scaley,side_thickness+wave_height-.2*wave_height])
        rotate([90,0,0])
        cylinder(h=20,r=screw_rad_back);
        translate([65*scalex,150*scaley,side_thickness+.2*wave_height])
        rotate([90,0,0])
        cylinder(h=20,r=screw_rad_back);
    }
}

if(make_display_test){
    difference(){
        translate([0,0,0.01])
        linear_extrude(9.98)
        square([70,45],center=true);
        display();
    }
}

if(make_test_piece){
    difference(){
        linear_extrude(12)
        polygon(polyRound(test_outline,polyRoundFn));
        
        translate([6.5,6.5,-0.01])
        cylinder(h=20.02,r=screw_rad_sides);
        translate([6.5,6.5,5]) nut_slot(cone=true,rad=screw_rad_sides);
     
        translate([4,18,5])
        rotate([90,0,0])
        rotate([0,0,-45])
        nut_slot(cone=false,rad=screw_rad_back);
    
        translate([4,24,5])
        rotate([90,0,0])
        cylinder(h=10,r=screw_rad_back);
    }
}

module back_plate(){
    difference(){translate([0,0,side_thickness+side_recess])
        scale([scalex,scaley,1])
        linear_extrude(wave_height-2*side_recess)
        polygon(polyRound(back_plate_outline,polyRoundFn));
    
 /*
 //Holes
 //switch
        translate([17*scalex,151*scaley,(side_thickness+wave_height/2)])
        rotate([90,0,0])
        rotate([0,0,90]){
            translate([-7.5,0,0]) cylinder(h=3,r=1);
            translate([7.5,0,0]) cylinder(h=3,r=1);
            translate([0,0,1.5])cube([7,3.5,3],center=true);
        }
// DC jack socket
            translate([23*scalex,151*scaley,side_thickness+wave_height-10])
            rotate([90,0,0])
            cylinder(h=3,r=3.5);
 // Speaker link
            translate([23*scalex,151*scaley,side_thickness+10])
            rotate([90,0,0])
            cylinder(h=3,r=3.5);
 */       
    }
}

module screw_holes(ht,rad,rad2){
        translate([6.5*scalex,6.5*scaley,0]) cylinder(h=ht,r1=rad,r2=rad2);
        translate([218.5*scalex,6.5*scaley,0]) cylinder(h=ht,r1=rad,r2=rad2);
        translate([218.5*scalex,143.5*scaley,0]) cylinder(h=ht,r1=rad,r2=rad2);
        translate([6.5*scalex,143.5*scaley,0]) cylinder(h=ht,r1=rad,r2=rad2);
        translate([112.5*scalex,143.5*scaley,0]) cylinder(h=ht,r1=rad,r2=rad2);
        translate([149*scalex,6.5*scaley,0]) cylinder(h=ht,r1=rad,r2=rad2);
 
    }

module nut_slot(cone=false,rad){
    rotate([0,0,-90])
    linear_extrude(nut_thickness)
    hull(){
        hex_nut();
        translate([0,15,0]) hex_nut();
    }
    //add a cone above the nut to assist printing cleanly
    if(cone){
        translate([0,0,nut_thickness])
        cylinder(h=3,r1=5.4/2,r2=rad);
    }
}
module nut_slots(){
//bottom left
    translate([6.5*scalex,6.5*scaley,0]) rotate([0,0,45]) nut_slot(cone=true,rad=screw_rad_sides);

//bottom right - i.e. bottom of waveguide.  
//Use 135 degree rotation to put slot 'inside' waveguide.  Use 45 degree rotation to put slot on outer face, e.g. if speaker will always be placed upright, and slots can be covered with rubber feet.
    translate([218.5*scalex,6.5*scaley,0]) rotate([0,0,135]) nut_slot(cone=true,rad=screw_rad_sides);//nut slots inside waveguide
//    translate([218.5*scalex,6.5*scaley,0]) rotate([0,0,45]) nut_slot(cone=true,rad=screw_rad_sides);//nut slots on outer face

//top right
    translate([218.5*scalex,143.5*scaley,0]) rotate([0,0,225]) nut_slot(cone=true,rad=screw_rad_sides);
//top left
    translate([6.5*scalex,143.5*scaley,0]) rotate([0,0,315]) nut_slot(cone=true,rad=screw_rad_sides);
//top middle
    translate([112.5*scalex,143.5*scaley,0]) rotate([0,0,315]) nut_slot(cone=true,rad=screw_rad_sides);
//bottom middle
    translate([149*scalex,6.5*scaley,0]) rotate([0,0,135]) nut_slot(cone=true,rad=screw_rad_sides);
    
}

module hex_nut(){
    rad=(nut_AF/2)/cos(30);
    nut_outline=[
        [rad*cos(30),rad*sin(30)],
        [0,rad],
        [-rad*cos(30),rad*sin(30)],
        [-rad*cos(30),-rad*sin(30)],
        [0,-rad],
        [rad*cos(30),-rad*sin(30)]
    ];
    polygon(nut_outline);
}
    
module waveguide(fillet=0){
    translate([0,0,side_thickness])
    polyRoundExtrude(waveguide_outline,wave_height,wave_fillet,fillet,polyRoundFn);
}

module left_side(){
    difference(){
        polyRoundExtrude(side_outline,side_thickness+side_recess,0,side_fillet,polyRoundFn);
        waveguide(fillet=0);
    }
}

module mounting_holes(pcd,rad,num,rot){
    for(i=[1:num]) {
        rotate([0,0,rot+i*(360/num)-180/num])
        translate([pcd/2,0,0])
        cylinder(h=10*scaley,r=rad);
    }
}

module display(){
//example code to demonstrate how to make a cutout for a display panel
//this example sized to suit Pimoroni display hat mini. (https://shop.pimoroni.com/products/display-hat-mini) 

    board_width=65.5;
    board_depth=35.5;
    LCD_width=48.5;

    linear_extrude(10){
        square([LCD_width,board_depth],center=true);
        square([56.5,17.2],center=true);
    }
    
    
    board_outline=[
    [board_width/2,board_depth/2,3],
    [-board_width/2,board_depth/2,3],
    [-board_width/2,-board_depth/2,3],
    [board_width/2,-board_depth/2,3]
    ];
    linear_extrude(8.5)
    polygon(polyRound(board_outline,polyRoundFn));
    
    translate([65/2-3.5,35/2-5.6,0]) cylinder(h=side_thickness+20,r=1.5);    
    translate([-65/2+3.5,35/2-5.6,0]) cylinder(h=side_thickness+20,r=1.5);
    translate([65/2-3.5,-35/2+6,0]) cylinder(h=side_thickness+20,r=1.5);    
    translate([-65/2+3.5,-35/2+6,0]) cylinder(h=side_thickness+20,r=1.5);
}

waveguide_outline=[
[0,0,corner_rad],
[160,0,25],
[194,70,150],
[194,119,4.5],
[186,119,3.5],
[186,66,23],
[136,66,20],
[136,124,4.5],
[128,124,3.5],
[128,70,17],
[88,70,14],
[88,130,4.5],
[80,130,3.5],
[80,65,13],
[133,65,100],
[179,55,10],
[156,13,10],
[148,12,15],
[138,6,10],
[13,6,8],
[7,13,8],
[7,65-extra_elec_depth/scaley,5],
[70,65-extra_elec_depth/scaley,13],
[70,144,11],
[103,144,14],
[103,84,3.5],
[111,84,4.5],
[111,144,17],
[156,144,20],
[156,86,3.5],
[163,86,4.5],
[163,144,23],
[218,144,24],
[213,5,8],
[215,0,5],
[225,0,corner_rad],
[225,150,corner_rad],
[71,150,0],
[71,148,0],
[61,148,0],
[61,72-extra_elec_depth/scaley,5],
[8,72-extra_elec_depth/scaley,5],
[8,139,0],
[11,139,0],
[11,148,0],
[8,148,0],
[8,150,0],
[0,150,corner_rad]
];

side_outline=[
[0,0,corner_rad],
[225,0,corner_rad],
[225,150,corner_rad],
[0,150,corner_rad]
];

back_plate_outline=[
[70.5,150,0],
[8.2,150,0],
[8.2,148.2,0],
[11.3,148.2,0],
[11.3,138.2,0],
[8.2,138.2,0],
[8.2,136.2,0],
[13.3,136.2,0],
[13.3,148.2,0],
[70.5,148.3,0]
];

test_outline=[
[0,0,corner_rad],
[20,0,0],
[20,6,0],
[13,6,8],
[7,13,8],
[7,20,0],
[0,20,0]
];

    