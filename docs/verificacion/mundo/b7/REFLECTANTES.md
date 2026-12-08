# B7+: reflectantes de linea central (cat's eyes)

Cambio: src/japon.c StudsDraw() — cubos calidos (nucleo 0.18 m + halo 0.30 m)
en la linea central cada ~20 m de arco, solo de noche (nightF > 0.35) o con
lluvia intensa, radio 250 m del oyente. Llamado desde JaponDraw junto a
LampGlowDraw.

Verificacion:
- noche 22 h, vista a 9 m del reflectante (senal 6028.2,11384.0):
  113 px de nucleo + visibles en cuadro (b7_stud_close_senal.png)
- mismo encuadre de dia 12 h: nucleo 5 px (apagado, gate correcto)
- color medio nucleo medido (254,214,149) ~ (255,214,150) exacto
- nota: la vista 'faros' no es determinista entre runs (el rival avanza),
  no sirve para A/B pixel
