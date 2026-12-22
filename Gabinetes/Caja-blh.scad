/* =====================================================================
 * BLH COMPACTA + BAHÍA LATERAL + REJILLA CURVA C/ HALO LED INDIRECTO
 * Parlante: Edifier EOF73-3 (aro 70mm, cono 47mm, diag 75mm, prof ~50mm)
 * Módulos:  RC522 (65x40) | ESP32-S3 (63x30) | TP4056 Micro USB | Joystick
 * Frente:   Anillo LED (70/63 mm) cubierto por rejilla curva flotante
 *           (funciona con filamento 100% opaco mediante luz indirecta)
 * Sin librerías externas: pegar y presionar F5.
 * ===================================================================== */

// --- 1. CONFIGURACIÓN GENERAL ---
// "ensamblado"         -> Vista explosionada de todas las piezas + fantasmas
// "corte"              -> Caja abierta + fantasmas internos
// "pieza_principal"    -> STL cuerpo (frente abajo, 0 soportes)
// "pieza_tapa_trasera" -> STL tapa trasera (cara ext. abajo, 0 soportes)
// "pieza_tapa_frontal" -> STL tapa frontal (cara ext. abajo, 0 soportes)
// "pieza_rejilla"      -> STL rejilla curva (patas abajo, soporte bajo cúpula)
modo_vista = "pieza_tapa_frontal";
$fn = 72;

// Ubicación de la bahía aislada: "costado" (guías + frontal completo) o "ninguna"
pos_elec   = "costado";
elec_libre = 56.0;      // Ancho interno lateral (caja final 195.5 x 180 mm)

// --- 2. MEDIDAS DEL PARLANTE (mm) ---
drv_aro_ext_d    = 70;
drv_cono_int_d   = 47;
drv_calado_d     = 65;
drv_torn_diag    = 75;
drv_torn_d       = 3.4;  // M3 pasante (4.2 si usás insertos)
drv_prof_total   = 50;
drv_vol_iman_cm3 = 75;

// --- 3. DIMENSIONES ACÚSTICAS Y DE PARED (mm) ---
ancho_acust   = 135;
alto_acust    = 180;
pared_ext     = 4.5;
pared_int     = 3.5;
pared_frente  = 4.0;
prof_canal    = 55.0;
tapa_trasera  = 3.5;

// --- 4. EXPANSIÓN Y SUAVIZADO DEL LABERINTO ---
ratio_garganta     = 0.50;
ratio_boca_sd      = 1.10;
factor_curva_codos = 1.00;  // 0 = 90° recto | 1.0 = arco área cte.
factor_filete_int  = 0.22;

// --- 5. GUÍAS DE MÓDULOS (bahía lateral, mm) ---
// A) RFID RC522 en pared lateral derecha (bobina mirando +X / arriba)
rc_largo       = 65.0;
rc_ancho       = 40.0;
rc_pcb_esp     = 1.8;
rc_holgura     = 0.6;
rc_solapa      = 2.0;
pared_rfid     = 1.6;
rc_y_pos       = 98.0;   // Ocupa Y = 98..163 mm
rc_z_apoyo     = 11.5;   // Ocupa Z = 11.5..51.5 mm

// B) ESP32-S3 en pared divisoria interna (63x30 mm)
esp_largo      = 63.0;
esp_ancho      = 30.0;
esp_pcb_esp    = 1.8;
esp_holgura    = 0.6;
esp_solapa     = 2.0;
esp_sep_pared  = 4.5;
esp_y_pos      = 54.0;   // Ocupa Y = 54..117 mm
esp_z_apoyo    = 14.0;   // Ocupa Z = 14..44 mm

// C) Cargador TP4056 Micro USB
chg_activo      = true;
chg_largo       = 28.0;
chg_ancho       = 17.5;
chg_pcb_esp     = 1.8;
chg_holgura     = 0.5;
chg_cy          = 68.0;
chg_z_apoyo     = 14.0;
chg_usb_y       = 10.0;
chg_usb_z       = 5.5;
chg_usb_pock_y  = 13.5;
chg_usb_pock_z  = 9.0;
chg_usb_rebaje  = 2.5;

// D) Joystick (rotado: 35mm en X, 27mm en Y)
joy_pcb_x          = 35.0;
joy_pcb_y          = 27.0;
joy_pcb_esp        = 1.8;
joy_holgura        = 0.5;
joy_palanca_d      = 25.0;
joy_agujero_d      = 30.0;
joy_poste_h        = 2.5;
joy_pared_cuna     = 2.2;
joy_cx             = ancho_acust + 20.5;
joy_cy             = 28.0;
joy_usar_tornillos = false;
joy_torn_sep_x     = 27.0;
joy_torn_sep_y     = 20.0;
joy_torn_d         = 2.6;

tapa_topes_modulos   = true;
joy_tope_tapa_activo = true;

// --- 6. TAPA FRONTAL, ANILLO LED Y REJILLA CURVA COBERTORA (mm) ---
tapa_frontal_esp     = 3.0;     // Espesor placa frontal
tapa_frontal_luz     = 6.5;     // Espacio libre detrás de tapa (libra LED y tornillos)
frontal_faldon_w     = 7.5;
frontal_tipo_rejilla = "panal"; // "panal" | "ranuras" | "anillos" | "abierta"

// Anillo LED (70 mm externo, 63 mm interno)
usar_anillo_led  = true;
led_ring_d_ext   = 70.0;
led_ring_d_int   = 63.0;
led_pared        = 1.4;         // Paredes cuna trasera
led_cradle_h     = 2.0;         // Bolsillo total: 3.8 mm (sobra p/ WS2812B ~3.2 mm)
led_puente_h     = 1.2;         // 4 puentes delanteros (tope PCB + 0 soportes)
led_holgura      = 0.4;
led_pasacables_d = 5.0;

// Rejilla curva que cubre al LED y crea halo indirecto de 360°
rej_r_ext          = 40.2;      // Ø 80.4 mm (cubre el anillo LED de Ø 70 mm)
rej_r_libre        = 26.5;      // Ø 53 mm boca en tapa (supera cono de 47 mm)
rej_r_perf         = 25.5;      // Ø 51 mm zona perforada (aro externo sólido tapa LEDs)
grilla_halo_luz    = 2.5;       // Altura del espacio perimetral por donde sale la luz
grilla_borde_h     = 1.2;       // Borde cilíndrico suave antes de iniciar la curva
grilla_domo_flecha = 6.5;       // Curvatura hacia afuera de la cúpula
grilla_esp         = 1.8;       // Espesor de la cúpula

// Fijación oculta de la rejilla desde atrás de la tapa frontal
rej_pata_r         = 38.5;      // Radio de las 4 patas (fuera del anillo LED)
rej_pata_angulos   = [30, 150, 210, 330]; // Simétricos en X, evitan cable (0°) y parlante (45°)
rej_torn_piloto_d  = 2.6;       // Piloto en patas p/ M3x6 (o 1.95 p/ pines de filamento 1.75)
rej_torn_tapa_d    = 3.2;       // Pasante en tapa p/ M3x6 (o 2.00 p/ pines de filamento 1.75)

// Texto opcional grabado 0.6 mm en bajorrelieve en el panel derecho
frontal_texto     = "";         // Ej: "ESPuino"
frontal_texto_tam = 9.0;

// =====================================================================
// CÁLCULOS AUTOMÁTICOS (ver panel "Consola")
// =====================================================================
Dd_mm  = (drv_aro_ext_d + drv_cono_int_d) / 2;
Sd_mm2 = PI * pow(Dd_mm / 2, 2);

h_garganta = (Sd_mm2 * ratio_garganta) / prof_canal;
h_boca     = (Sd_mm2 * ratio_boca_sd)  / prof_canal;
exp_ratio  = h_boca / h_garganta;

h_codo1 = h_garganta * pow(exp_ratio, 0.30);
h_codo2 = h_garganta * pow(exp_ratio, 0.65);

R1 = max(0, h_garganta * factor_curva_codos);
R2 = max(0, h_codo1    * factor_curva_codos);
R3 = max(0, h_codo2    * factor_curva_codos);
r_filete_int = min(h_garganta * factor_filete_int, 6.0);

ancho_total = ancho_acust + (pos_elec == "costado" ? elec_libre + pared_ext : 0);
alto_total  = alto_acust;
z_tot_f     = tapa_frontal_esp + tapa_frontal_luz;
prof_total  = z_tot_f + pared_frente + prof_canal + tapa_trasera;
luz_iman    = (pared_frente + prof_canal) - drv_prof_total;

x_e_min     = ancho_acust;
x_e_max     = ancho_total - pared_ext;
x_rfid_cara = ancho_total - pared_rfid;
slot_rc_x   = rc_pcb_esp + rc_holgura;
slot_esp_x  = esp_pcb_esp + esp_holgura;
x_chg_min   = x_e_max - chg_largo;
chg_usb_z_c = chg_z_apoyo + chg_pcb_esp + 1.5;

// Recinto acústico
x_min = pared_ext;
x_max = ancho_acust - pared_ext;
y_min = pared_ext;
y_max = alto_acust - pared_ext;

ax1 = x_min;               ay1 = y_min + h_boca;
ax2 = x_max - h_codo2;     ay2 = y_min + h_codo2;
bx1 = ax2;                 by1 = ay2;
bx2 = x_max - h_codo1;     by2 = y_max - h_codo1;
cx1 = bx2;                 cy1 = by2;
cx2 = x_min + h_garganta;  cy2 = y_max - h_garganta;

drv_cx      = (x_min + min(ax2, bx2)) / 2;
drv_cy      = (max(ay1, ay2) + min(cy1, cy2)) / 2;
torn_offset = (drv_torn_diag / sqrt(2)) / 2;

led_cx = drv_cx;
led_cy = drv_cy;
led_pasacables_x = x_e_min + 15.0;
led_pasacables_y = drv_cy;
frontal_texto_x  = (pos_elec == "costado") ? x_e_min + elec_libre/2 : drv_cx;
frontal_texto_y  = (pos_elec == "costado") ? 115.0 : 32.0;

// Geometría del casquete esférico de la rejilla
rej_z_borde = grilla_halo_luz + grilla_borde_h;
rej_z_top   = rej_z_borde + grilla_domo_flecha;
dome_R_ext  = (pow(rej_r_ext, 2) + pow(grilla_domo_flecha, 2)) / (2 * grilla_domo_flecha);
dome_zc     = rej_z_top - dome_R_ext;
dome_ang    = asin(rej_r_ext / dome_R_ext);

// 6 postes sólidos compartidos por ambas tapas
pts_tornillos_acust = [
    [x_min + 3.0, y_max - 3.0],
    [x_max - 3.0, y_max - 3.0],
    [x_max - 3.0, y_min + 3.0],
    [x_min + 4.0, ay1 + pared_int/2 + 4.0]
];
pts_tornillos_elec = (pos_elec == "costado") ? [
    [ancho_total - pared_ext - 4.0, pared_ext + 4.0],
    [ancho_total - pared_ext - 4.0, alto_acust - pared_ext - 4.0]
] : [];
pts_tornillos = concat(pts_tornillos_acust, pts_tornillos_elec);

// Estimaciones acústicas
L1 = (x_max - h_codo1/2) - (x_min + h_garganta/2);
L2 = (y_max - h_codo1/2) - (y_min + h_codo2/2);
L3 = (x_max - h_codo2/2) - x_min;
L_total_mm = (L1 + L2 + L3) * (1 - 0.04 * factor_curva_codos);
cam_w_prom   = ((ax2 + bx2)/2 - x_min) - pared_int;
cam_h_prom   = ((cy1 + cy2)/2 - (ay1 + ay2)/2) - pared_int;
Vb_neto_cm3  = max(10, (cam_w_prom * cam_h_prom * prof_canal) / 1000 - drv_vol_iman_cm3);
c_mm_s        = 343000;
f_cuarto_onda = c_mm_s / (4 * L_total_mm * 1.15);
fh_camara     = (c_mm_s * h_garganta * prof_canal) / (2 * PI * (Vb_neto_cm3 * 1000));

echo("================ RESUMEN DEL DISEÑO ================");
echo(str("Exterior caja: ", ancho_total, " x ", alto_total, " x ", prof_total,
         " mm | En punta rejilla curva: ", prof_total + rej_z_top, " mm"));
echo(str("Rejilla Ø ", 2*rej_r_ext, " mm cubre LED Ø ", led_ring_d_ext,
         " mm | Halo luz indirecta: ", grilla_halo_luz, " mm | Pendiente domo: ", round(dome_ang*10)/10, "°"));
echo(str("Bolsillo LED prof.: ", (tapa_frontal_esp - led_puente_h) + led_cradle_h,
         " mm | Luz sobre tornillos parlante: ", tapa_frontal_luz - led_cradle_h, " mm"));
echo(str("Laberinto L: ~", round(L_total_mm), " mm -> 1/4 onda: ~", round(f_cuarto_onda),
         " Hz | Cámara Vb: ", round(Vb_neto_cm3), " cm3 -> fh: ~", round(fh_camara), " Hz"));
echo("====================================================");

// =====================================================================
// MÓDULOS 2D DEL RECINTO
// =====================================================================
module contorno_total_2d() {
    offset(r = 3) offset(r = -3) square([ancho_total, alto_total]);
}

module tabique_2d(p1, p2, esp) {
    hull() {
        translate(p1) circle(d = esp);
        translate(p2) circle(d = esp);
    }
}

module esquina_curva_2d(p_esq, R, sx, sy) {
    eps = 0.2;
    translate(p_esq) scale([sx, sy])
    difference() {
        translate([-eps, -eps]) square([R + eps, R + eps]);
        translate([R, R]) circle(r = R);
    }
}

module boca_corte_2d() {
    translate([-1, y_min])
        square([pared_ext + 1.1, (ay1 - pared_int/2) - y_min]);
}

module laberinto_bruto_2d() {
    difference() {
        square([ancho_acust, alto_acust]);
        translate([x_min, y_min])
            square([ancho_acust - 2*pared_ext, alto_acust - 2*pared_ext]);
        boca_corte_2d();
    }
    tabique_2d([ax1, ay1], [ax2, ay2], pared_int);
    tabique_2d([bx1, by1], [bx2, by2], pared_int);
    tabique_2d([cx1, cy1], [cx2, cy2], pared_int);
    if (R1 > 0.5) esquina_curva_2d([x_min, y_max], R1,  1, -1);
    if (R2 > 0.5) esquina_curva_2d([x_max, y_max], R2, -1, -1);
    if (R3 > 0.5) esquina_curva_2d([x_max, y_min], R3, -1,  1);
}

module perfil_laberinto_2d() {
    intersection() {
        contorno_total_2d();
        difference() {
            if (r_filete_int > 0.2)
                offset(r = -r_filete_int) offset(r = r_filete_int) laberinto_bruto_2d();
            else
                laberinto_bruto_2d();
            boca_corte_2d();
        }
    }
}

module perfil_electronica_2d() {
    if (pos_elec == "costado") {
        difference() {
            intersection() {
                contorno_total_2d();
                translate([x_e_min - 0.1, -1])
                    square([elec_libre + pared_ext + 2, alto_total + 2]);
            }
            translate([x_e_min, pared_ext])
                square([elec_libre, alto_acust - 2*pared_ext]);
            translate([x_e_max - 0.1, rc_y_pos - rc_holgura])
                square([(pared_ext - pared_rfid) + 0.1, rc_largo + 2*rc_holgura]);
        }
    }
}

// =====================================================================
// GUÍAS INTERNAS DE MÓDULOS (bahía lateral, sin silicona)
// =====================================================================
module guias_rc522_2d() {
    esp_ri = 2.4; esp_lab = 2.2;
    y0 = rc_y_pos - rc_holgura;
    y1 = rc_y_pos + rc_largo + rc_holgura;
    x_lip0 = x_rfid_cara - slot_rc_x - esp_lab;
    w_tot  = (x_rfid_cara + 0.2) - x_lip0;

    translate([x_lip0, y0 - esp_ri])      square([w_tot, esp_ri]);
    translate([x_lip0, y0])               square([esp_lab, rc_solapa]);
    translate([x_lip0, y1])               square([w_tot, esp_ri]);
    translate([x_lip0, y1 - rc_solapa])   square([esp_lab, rc_solapa]);
}

module guias_esp32_2d() {
    esp_ri = 2.4; esp_lab = 2.2;
    y0 = esp_y_pos - esp_holgura;
    y1 = esp_y_pos + esp_largo + esp_holgura;
    x_pcb0 = x_e_min + esp_sep_pared;
    x_lip0 = x_pcb0 + slot_esp_x;
    w_tot  = (x_lip0 + esp_lab) - (x_e_min - 0.2);

    translate([x_e_min - 0.2, y0 - esp_ri])     square([w_tot, esp_ri]);
    translate([x_e_min - 0.2, y0])              square([esp_sep_pared + 0.2, esp_solapa]);
    translate([x_lip0,        y0])              square([esp_lab, esp_solapa]);
    translate([x_e_min - 0.2, y1])              square([w_tot, esp_ri]);
    translate([x_e_min - 0.2, y1 - esp_solapa]) square([esp_sep_pared + 0.2, esp_solapa]);
    translate([x_lip0,        y1 - esp_solapa]) square([esp_lab, esp_solapa]);
}

module apoyos_inferiores_modulos_3d() {
    h_rc = rc_z_apoyo - pared_frente;
    if (h_rc > 0.2)
        translate([x_rfid_cara - slot_rc_x, rc_y_pos - rc_holgura, pared_frente - 0.1])
            cube([slot_rc_x + 0.2, rc_largo + 2*rc_holgura, h_rc + 0.1]);

    h_esp = esp_z_apoyo - pared_frente;
    if (h_esp > 0.2) {
        x0 = x_e_min + esp_sep_pared;
        translate([x0 - 0.1, esp_y_pos - esp_holgura, pared_frente - 0.1])
            cube([slot_esp_x + 0.1, 7.0, h_esp + 0.1]);
        translate([x0 - 0.1, esp_y_pos + esp_largo + esp_holgura - 7.0, pared_frente - 0.1])
            cube([slot_esp_x + 0.1, 7.0, h_esp + 0.1]);
    }
}

module cuna_tp4056_3d() {
    iy    = chg_ancho + 2*chg_holgura;
    t     = 2.2;
    h_ap  = chg_z_apoyo - pared_frente;
    h_pa  = h_ap + chg_pcb_esp + 3.0;
    x0    = x_chg_min - 2.4;
    len_x = (x_e_max + 0.2) - x0;

    for (sy = [-1, 1]) {
        y_wall = (sy < 0) ? (chg_cy - iy/2 - t) : (chg_cy + iy/2);
        translate([x0, y_wall, pared_frente - 0.1])
            cube([len_x, t, h_pa + 0.1]);

        y_ap = (sy < 0) ? (chg_cy - iy/2 - 0.1) : (chg_cy + iy/2 - 2.1);
        translate([x_chg_min, y_ap, pared_frente - 0.1])
            cube([chg_largo + 0.2, 2.2, h_ap + 0.1]);

        y_st = (sy < 0) ? (chg_cy - iy/2 - t) : (chg_cy + iy/2 - 4.0);
        translate([x0, y_st, pared_frente - 0.1])
            cube([2.4, 4.0 + t, h_pa + 0.1]);
    }
}

module recorte_usb_tp4056_3d() {
    translate([x_e_max - 1.0, chg_cy - chg_usb_y/2, chg_usb_z_c - chg_usb_z/2])
        cube([(ancho_total - x_e_max) + 2.0, chg_usb_y, chg_usb_z]);
    translate([ancho_total - chg_usb_rebaje, chg_cy - chg_usb_pock_y/2, chg_usb_z_c - chg_usb_pock_z/2])
        cube([chg_usb_rebaje + 1.0, chg_usb_pock_y, chg_usb_pock_z]);
}

module cuna_joystick_3d() {
    ix = joy_pcb_x + 2*joy_holgura;
    iy = joy_pcb_y + 2*joy_holgura;
    t  = joy_pared_cuna;
    brazo_x = 7.5; brazo_y = 5.5;
    ap_x = 5.5; ap_y = 5.0;
    h_cuello = joy_poste_h + 4.0;

    translate([joy_cx, joy_cy, pared_frente - 0.1])
    difference() {
        union() {
            for (sx = [-1, 1], sy = [-1, 1]) {
                scale([sx, sy, 1]) {
                    translate([ix/2 - brazo_x, iy/2, 0])
                        cube([brazo_x + t, t, h_cuello + 0.1]);
                    translate([ix/2, iy/2 - brazo_y, 0])
                        cube([t, brazo_y + t, h_cuello + 0.1]);
                    translate([ix/2 - ap_x, iy/2 - ap_y, 0])
                        cube([ap_x + 0.1, ap_y + 0.1, joy_poste_h + 0.1]);
                }
            }
        }
        cylinder(d = joy_agujero_d, h = h_cuello + 1);
    }
}

module postes_tapa_2d() {
    for (p = pts_tornillos) translate(p) circle(d = 8);
}

module agujeros_tapa_2d(diam) {
    for (p = pts_tornillos) translate(p) circle(d = diam);
}

// =====================================================================
// TÚNEL PASACABLES, CUERPO PRINCIPAL Y TAPA TRASERA
// =====================================================================
module tunel_pasacables(hueco = false) {
    alto_ext = hueco ? 4.0 : 6.1;
    ancho_t  = hueco ? 4.5 : 9.0;
    z0       = hueco ? pared_frente : pared_frente - 0.1;
    extra    = hueco ? 1.0 : 0.0;

    if (pos_elec == "costado") {
        xb = bx1 + (bx2 - bx1) * (drv_cy - by1) / (by2 - by1);
        x1 = xb - pared_int/2 - 3;
        x2 = ancho_acust + 1;
        translate([x1 - extra, drv_cy - ancho_t/2, z0])
            cube([(x2 - x1) + 2*extra, ancho_t, alto_ext]);
    }
}

module pieza_principal() {
    difference() {
        union() {
            linear_extrude(pared_frente) contorno_total_2d();

            translate([0, 0, pared_frente])
            linear_extrude(prof_canal) {
                perfil_laberinto_2d();
                perfil_electronica_2d();
                intersection() {
                    contorno_total_2d();
                    postes_tapa_2d();
                }
            }

            if (pos_elec == "costado") {
                translate([0, 0, pared_frente])
                linear_extrude(prof_canal) {
                    guias_rc522_2d();
                    guias_esp32_2d();
                }
                apoyos_inferiores_modulos_3d();
                cuna_joystick_3d();
                if (chg_activo) cuna_tp4056_3d();
            }

            tunel_pasacables(hueco = false);
        }

        translate([drv_cx, drv_cy, -1])
            cylinder(d = drv_calado_d, h = pared_frente + 2);
        for (sx = [-1, 1], sy = [-1, 1])
            translate([drv_cx + sx*torn_offset, drv_cy + sy*torn_offset, -1])
                cylinder(d = drv_torn_d, h = pared_frente + 2);

        if (pos_elec == "costado") {
            translate([joy_cx, joy_cy, -1])
                cylinder(d = joy_agujero_d, h = pared_frente + 2);
            if (joy_usar_tornillos) {
                for (sx = [-1, 1], sy = [-1, 1])
                    translate([joy_cx + sx*joy_torn_sep_x/2,
                               joy_cy + sy*joy_torn_sep_y/2,
                               pared_frente - 0.1])
                        cylinder(d = joy_torn_d, h = joy_poste_h + 1);
            }
            if (chg_activo) recorte_usb_tp4056_3d();
            if (usar_anillo_led)
                translate([led_pasacables_x, led_pasacables_y, -1])
                    cylinder(d = led_pasacables_d, h = pared_frente + 2);
        }

        tunel_pasacables(hueco = true);

        translate([0, 0, pared_frente + prof_canal - 20])
            linear_extrude(22) agujeros_tapa_2d(2.8);
        translate([0, 0, -1])
            linear_extrude(13) agujeros_tapa_2d(2.8);
    }
}

module pieza_tapa_trasera_caja() {
    linear_extrude(tapa_trasera)
    difference() {
        contorno_total_2d();
        agujeros_tapa_2d(3.4);
    }

    if (pos_elec == "costado" && tapa_topes_modulos) {
        h_rc = (pared_frente + prof_canal) - (rc_z_apoyo + rc_ancho) - 0.5;
        if (h_rc > 1) {
            x_rc_t = x_rfid_cara - slot_rc_x/2;
            for (py = [rc_y_pos + 10, rc_y_pos + rc_largo - 10])
                translate([x_rc_t - 1.1, py - 4, -h_rc])
                    cube([2.2, 8.0, h_rc + 0.1]);
        }
        h_esp = (pared_frente + prof_canal) - (esp_z_apoyo + esp_ancho) - 0.5;
        if (h_esp > 1) {
            x_esp_t = x_e_min + esp_sep_pared + slot_esp_x/2;
            for (py = [esp_y_pos + 10, esp_y_pos + esp_largo - 10])
                translate([x_esp_t - 1.1, py - 4, -h_esp])
                    cube([2.2, 8.0, h_esp + 0.1]);
        }
        if (chg_activo) {
            h_chg = prof_canal - ((chg_z_apoyo - pared_frente) + chg_pcb_esp) - 0.3;
            if (h_chg > 2) {
                for (sy = [-1, 1])
                    translate([x_chg_min + 11.0, chg_cy + sy*(chg_ancho/2 - 1.0), -h_chg])
                        cylinder(d1 = 3.2, d2 = 6.5, h = h_chg + 0.1);
            }
        }
        if (joy_tope_tapa_activo) {
            h_joy = prof_canal - (joy_poste_h + joy_pcb_esp) - 0.3;
            if (h_joy > 2) {
                for (sx = [-1, 1], sy = [-1, 1]) {
                    px = joy_cx + sx*(joy_pcb_x/2 - 2.0);
                    py = joy_cy + sy*(joy_pcb_y/2 - 2.0);
                    translate([px, py, -h_joy])
                        cylinder(d1 = 4.5, d2 = 11.0, h = h_joy + 0.1);
                }
            }
        }
    }
}

module pieza_tapa_trasera() {
    translate([ancho_total, 0, tapa_trasera])
    rotate([0, 180, 0])
        pieza_tapa_trasera_caja();
}

// =====================================================================
// REJILLA CURVA COBERTORA (HALO INDIRECTO 360° SIN FILAMENTO TRANSLÚCIDO)
// =====================================================================
module patron_rejilla_2d(radio_clip) {
    if (frontal_tipo_rejilla == "panal") {
        hex_d  = 6.5;
        paso   = 8.0;
        paso_y = paso * sqrt(3) / 2;
        intersection() {
            circle(r = radio_clip);
            for (fila = [-5 : 5], col = [-5 : 5]) {
                ox = (fila % 2 == 0) ? 0 : paso / 2;
                translate([col * paso + ox, fila * paso_y])
                    rotate([0, 0, 30]) circle(d = hex_d, $fn = 6);
            }
        }
    } else if (frontal_tipo_rejilla == "ranuras") {
        intersection() {
            circle(r = radio_clip);
            for (y = [-21 : 7.0 : 21])
                translate([0, y])
                hull() {
                    translate([-radio_clip, 0]) circle(d = 4.6);
                    translate([ radio_clip, 0]) circle(d = 4.6);
                }
        }
    } else if (frontal_tipo_rejilla == "anillos") {
        intersection() {
            circle(r = radio_clip);
            difference() {
                union() {
                    for (r = [7, 14, 21])
                        difference() { circle(r = r + 2.0); circle(r = r - 2.0); }
                }
                for (a = [0, 120, 240])
                    rotate([0, 0, a]) translate([0, -1.6]) square([radio_clip + 2, 3.2]);
            }
        }
    } else {
        circle(r = radio_clip);
    }
}

module envolvente_ext_domo() {
    intersection() {
        cylinder(r = rej_r_ext, h = rej_z_top + 1, $fn = 96);
        union() {
            cylinder(r = rej_r_ext, h = rej_z_borde, $fn = 96);
            translate([0, 0, dome_zc]) sphere(r = dome_R_ext, $fn = 96);
        }
    }
}

module pieza_rejilla() {
    // Coordenadas de impresión: 4 patas en Z=0, cúpula flota en Z=grilla_halo_luz..rej_z_top
    difference() {
        union() {
            // 1. Cúpula curva hueca (faldón externo sólido r=25.5..40.2 tapa y difunde LEDs)
            difference() {
                intersection() {
                    envolvente_ext_domo();
                    translate([0, 0, grilla_halo_luz])
                        cylinder(r = rej_r_ext + 1, h = rej_z_top, $fn = 96);
                }
                // Cavidad interna reflectora (constante 1.8 mm de espesor vertical)
                translate([0, 0, dome_zc - grilla_esp])
                    sphere(r = dome_R_ext, $fn = 96);
                // Malla central solo sobre el parlante (deja el aro sobre el LED sólido)
                translate([0, 0, -1])
                    linear_extrude(rej_z_top + 3)
                        patron_rejilla_2d(rej_r_perf);
            }

            // 2. 4 patas perimetrales sólidas (dejan ~85% del perímetro abierto p/ halo)
            intersection() {
                envolvente_ext_domo();
                for (a = rej_pata_angulos)
                    rotate([0, 0, a])
                    translate([rej_pata_r, 0, 0])
                        cylinder(d = 5.4, h = rej_z_borde + 3, $fn = 36);
            }
        }

        // 3. 4 agujeros piloto ciegos (3.3 mm prof. -> deja >=1 mm sólido en el frente)
        for (a = rej_pata_angulos)
            rotate([0, 0, a])
            translate([rej_pata_r, 0, -0.2])
                cylinder(d = rej_torn_piloto_d, h = 3.5, $fn = 32);
    }
}

// =====================================================================
// TAPA FRONTAL DESMONTABLE (Z = -z_tot_f .. 0)
// =====================================================================
module pieza_tapa_frontal_caja() {
    difference() {
        union() {
            // 1. Placa frontal exterior
            translate([0, 0, -z_tot_f])
                linear_extrude(tapa_frontal_esp) contorno_total_2d();

            // 2. Faldón perimetral + 6 apoyos de tornillo
            translate([0, 0, -tapa_frontal_luz])
            linear_extrude(tapa_frontal_luz)
            intersection() {
                contorno_total_2d();
                union() {
                    difference() {
                        contorno_total_2d();
                        offset(r = -frontal_faldon_w) contorno_total_2d();
                    }
                    for (p = pts_tornillos) translate(p) circle(d = 9);
                }
            }

            // 3. Cuna circular trasera para el anillo LED (70/63 mm)
            if (usar_anillo_led) {
                difference() {
                    translate([led_cx, led_cy, -tapa_frontal_luz - 0.1])
                    linear_extrude(led_cradle_h + 0.1)
                    union() {
                        difference() {
                            circle(d = led_ring_d_ext + 2*led_holgura + 2*led_pared, $fn = 96);
                            circle(d = led_ring_d_ext + 2*led_holgura, $fn = 96);
                        }
                        difference() {
                            circle(d = led_ring_d_int - 2*led_holgura, $fn = 96);
                            circle(d = led_ring_d_int - 2*led_holgura - 2*led_pared, $fn = 96);
                        }
                    }
                    // Muesca de salida de cables hacia el pasacables lateral
                    ang_c = atan2(led_pasacables_y - led_cy, led_pasacables_x - led_cx);
                    translate([led_cx, led_cy, -tapa_frontal_luz - 0.5])
                    rotate([0, 0, ang_c])
                        translate([led_ring_d_ext/2 - 0.5, -3.5, 0])
                            cube([led_holgura + led_pared + 3.0, 7.0, led_cradle_h + 1.0]);
                }

                // Trabas guía para llevar los 3 cables del LED hasta la bahía lateral
                if (pos_elec == "costado") {
                    for (xg = [led_cx + 56, led_cx + 82])
                        for (sy = [-1, 1])
                            translate([xg - 3, led_cy + sy*4.0 - 1.0, -tapa_frontal_luz - 0.1])
                                cube([6.0, 2.0, 2.1]);
                }
            }
        }

        // Abertura central del parlante
        translate([drv_cx, drv_cy, -z_tot_f - 1])
            cylinder(r = rej_r_libre, h = tapa_frontal_esp + 2, $fn = 96);

        // Ventana anular abierta para que los LEDs iluminen el interior de la cúpula
        if (usar_anillo_led) {
            // Tramo delantero abierto (con 4 puentes finos de 2.4 mm a 45° para retener PCB)
            translate([led_cx, led_cy, -z_tot_f - 0.5])
            linear_extrude(led_puente_h + 0.6)
            difference() {
                difference() {
                    circle(d = led_ring_d_ext + 2*led_holgura, $fn = 96);
                    circle(d = led_ring_d_int - 2*led_holgura, $fn = 96);
                }
                for (a = [45, 135, 225, 315])
                    rotate([0, 0, a])
                        translate([led_ring_d_int/2 - 2, -1.2])
                            square([led_ring_d_ext/2 - led_ring_d_int/2 + 4, 2.4]);
            }
            // Tramo trasero 360° continuo donde apoya la PCB del anillo
            translate([led_cx, led_cy, -z_tot_f + led_puente_h])
            linear_extrude(tapa_frontal_esp - led_puente_h + 0.5)
            difference() {
                circle(d = led_ring_d_ext + 2*led_holgura, $fn = 96);
                circle(d = led_ring_d_int - 2*led_holgura, $fn = 96);
            }
        }

        // 4 agujeros pasantes para atornillar/encastrar la rejilla curva desde atrás
        for (a = rej_pata_angulos)
            translate([drv_cx + rej_pata_r * cos(a), drv_cy + rej_pata_r * sin(a), -z_tot_f - 1])
                cylinder(d = rej_torn_tapa_d, h = tapa_frontal_esp + 2, $fn = 32);

        // Calado del joystick
        if (pos_elec == "costado")
            translate([joy_cx, joy_cy, -z_tot_f - 1])
                cylinder(d = joy_agujero_d, h = z_tot_f + 2);

        // 6 agujeros pasantes M3 + avellanado cilíndrico exterior (M3x16 o M3x18)
        translate([0, 0, -z_tot_f - 1])
            linear_extrude(z_tot_f + 2) agujeros_tapa_2d(3.4);
        translate([0, 0, -z_tot_f - 0.5])
            linear_extrude(2.7) agujeros_tapa_2d(6.2);

        // Texto opcional grabado en bajorrelieve
        if (frontal_texto != "") {
            translate([frontal_texto_x, frontal_texto_y, -z_tot_f - 0.1])
            linear_extrude(0.7)
            mirror([1, 0, 0])
                text(frontal_texto, size = frontal_texto_tam,
                     font = "Liberation Sans:style=Bold",
                     halign = "center", valign = "center");
        }
    }
}

module pieza_tapa_frontal() {
    translate([0, 0, z_tot_f])
        pieza_tapa_frontal_caja();
}

// =====================================================================
// FANTASMAS VISUALES (no se exportan al STL)
// =====================================================================
module fantasmas_internos() {
    %color("crimson", 0.35) {
        translate([drv_cx, drv_cy, -2]) cylinder(d = drv_aro_ext_d, h = 4);
        translate([drv_cx, drv_cy, 0])  cylinder(d1 = drv_calado_d, d2 = 46, h = drv_prof_total);
    }
    if (pos_elec == "costado") {
        %color("DodgerBlue", 0.55)
            translate([x_rfid_cara - rc_pcb_esp - 0.2, rc_y_pos, rc_z_apoyo])
                cube([rc_pcb_esp, rc_largo, rc_ancho]);
        %color("DarkSlateGray", 0.55)
            translate([x_e_min + esp_sep_pared + 0.2, esp_y_pos, esp_z_apoyo])
                cube([esp_pcb_esp, esp_largo, esp_ancho]);
        if (chg_activo)
            %color("Orange", 0.65)
                translate([x_chg_min, chg_cy - chg_ancho/2, chg_z_apoyo])
                    cube([chg_largo, chg_ancho, chg_pcb_esp]);
        %color("LimeGreen", 0.55) {
            translate([joy_cx - joy_pcb_x/2, joy_cy - joy_pcb_y/2, pared_frente + joy_poste_h])
                cube([joy_pcb_x, joy_pcb_y, joy_pcb_esp]);
            translate([joy_cx, joy_cy, -15.5])
                cylinder(d = joy_palanca_d, h = 15);
        }
    }
}

module fantasma_anillo_led() {
    if (usar_anillo_led) {
        %color("Aqua", 0.75)
        translate([led_cx, led_cy, -z_tot_f + led_puente_h])
        linear_extrude(3.2)
        difference() {
            circle(d = led_ring_d_ext, $fn = 96);
            circle(d = led_ring_d_int, $fn = 96);
        }
    }
}

// =====================================================================
// RENDERIZADO
// =====================================================================
if (modo_vista == "ensamblado") {
    // Rejilla curva flotante explosionada adelante
    translate([drv_cx, drv_cy, -46 - z_tot_f])
    rotate([180, 0, 0])
        color("SlateGray") pieza_rejilla();

    // Tapa frontal + anillo LED ubicado en su bolsillo
    translate([0, 0, -22]) {
        color("LightSteelBlue") pieza_tapa_frontal_caja();
        fantasma_anillo_led();
    }

    // Cuerpo principal + módulos
    color("SteelBlue") pieza_principal();
    fantasmas_internos();

    // Tapa trasera
    color("DimGray")
        translate([0, 0, pared_frente + prof_canal + 22]) pieza_tapa_trasera_caja();

} else if (modo_vista == "corte") {
    color("SteelBlue") pieza_principal();
    fantasmas_internos();
} else if (modo_vista == "pieza_principal") {
    pieza_principal();
} else if (modo_vista == "pieza_tapa_trasera") {
    pieza_tapa_trasera();
} else if (modo_vista == "pieza_tapa_frontal") {
    pieza_tapa_frontal();
} else if (modo_vista == "pieza_rejilla") {
    pieza_rejilla();
}