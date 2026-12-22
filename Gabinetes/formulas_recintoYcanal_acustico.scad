 /* === MOTOR ACÚSTICO PARAMÉTRICO (BLH) === */

// 1. Datos de tu parlante (ejemplo referencia: driver 3" tipo Dayton DMA80)
driver_Sd_cm2   = 31.2;   // Área efectiva del cono (Sd) en cm^2
driver_vol_cm3  = 35;     // Volumen aprox. que ocupa el imán/canasta dentro de la cámara

// 2. Objetivos de filtrado acústico
fc_hz           = 95;     // Corte inferior de la bocina (pasa-altos acústico)
fh_hz           = 260;    // Corte superior de la cámara trasera (pasa-bajos acústico)

// 3. Restricciones físicas / geométricas
canal_ancho_mm  = 90;     // Ancho interno del laberinto (equivale a wave_height en el script)
ratio_garganta  = 0.65;   // Relación St / Sd (0.5 a 0.8 típico en BLH)
ratio_boca      = 4.5;    // Expansión Sm / St (3 a 6 viable en impresión 3D)

// --- Cálculos físicos ---
c_mm_s = 343000;                          // Velocidad del sonido en mm/s
St_mm2 = (driver_Sd_cm2 * 100) * ratio_garganta;
Sm_mm2 = St_mm2 * ratio_boca;

// Altura (abertura en plano XY) en garganta y boca
h_garganta_mm = St_mm2 / canal_ancho_mm;
h_boca_mm     = Sm_mm2 / canal_ancho_mm;

// Constante exponencial y longitud necesaria del laberinto
m_inv_mm = (4 * PI * fc_hz) / c_mm_s;
L_horn_mm = (1 / m_inv_mm) * ln(Sm_mm2 / St_mm2);

// Frecuencia de cuarto de onda asociada a esa longitud
f_quarter_wave = c_mm_s / (4 * L_horn_mm);

// Volumen de cámara trasera requerido para filtrar por encima de fh_hz
Vb_aire_mm3 = (c_mm_s * St_mm2) / (2 * PI * fh_hz);
Vb_bruto_cm3 = (Vb_aire_mm3 / 1000) + driver_vol_cm3;

// --- Reporte en consola ---
echo("=== RESUMEN ACÚSTICO ===");
echo(str("Garganta (St): ", round(St_mm2/100*10)/10, " cm2 -> abertura: ", round(h_garganta_mm*10)/10, " mm"));
echo(str("Boca (Sm):     ", round(Sm_mm2/100*10)/10, " cm2 -> abertura: ", round(h_boca_mm*10)/10, " mm"));
echo(str("Longitud del laberinto (L): ", round(L_horn_mm), " mm"));
echo(str("Banda útil de la bocina: ", fc_hz, " Hz a ", fh_hz, " Hz"));
echo(str("Resonancia 1/4 de onda aprox.: ", round(f_quarter_wave), " Hz"));
echo(str("Cámara trasera (aire neto): ", round(Vb_aire_mm3/1000), " cm3 | Bruto (con imán): ", round(Vb_bruto_cm3), " cm3"));

// Función auxiliar: abertura del canal en cualquier posición x (en mm)
function abertura_en(x) = h_garganta_mm * exp(m_inv_mm * x);