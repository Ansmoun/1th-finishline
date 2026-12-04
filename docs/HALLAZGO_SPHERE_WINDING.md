# Hallazgo: winding de `sphere()` y sombra de parametro `rz` (personaje anime)

Sesion ALFA activa 2026-12-04. Documentado para que NINGUN agente repita
estas 2 horas de depuracion: el sintoma era "la cara del personaje no se ve,
se ve la nuca". Aplica a `tools/chars/anime_char.py` y a cualquier geometria
esferica nueva generada con el patron del escritor GLB del proyecto.

## Causa 1: `rz = math.radians(rot_z_deg)` pisaba el radio Z

`sphere(cx, cy, cz, rx, ry, rz, ..., rot_z_deg=0.0)` usa `rz` como radio Z,
pero la linea 120 reasignaba `rz = math.radians(rot_z_deg)`. Con
`rot_z_deg=0` (todas las llamadas) el termino `cz + z * rz` multiplicaba Z
por 0.0: **la esfera colapsaba a un disco plano con Z=0 en todos los
vertices**. Verificado dumpeando el GLB: `Z range 0.000..0.000`. Fix:
renombrar la variable de rotacion a `rot`.

Leccion: al dumpear geometria, verificar SIEMPRE el rango de los 3 ejes de
cada parte antes de hipotetizar sobre UVs o render.

## Causa 2: winding de `sphere()` invertido para RLSW

Con la esfera ya tridimensional, la cara seguia sin verse y la camara
frontal mostraba la nuca. Test de franjas U (4 colores por cuartos) +
escaneo programmatico de pixeles: la camara frontal (-Z) veia UNICAMENTE
las bandas u=[0,0.5] (hemisferio +Z, la nuca). Conclusion: **RLSW culls
backfaces con winding contrario al que genera `sphere()`** (los `tube()` y
`cone()` del mismo archivo renderizan bien; en coches no se noto porque sus
esferas son color plano).

Fix: invertir el orden de indices en `sphere()`:
`idx += [a, c, b, b, c, d]` -> `idx += [a, b, c, b, d, c]`.

Verificacion post-fix (escaneo de pixeles con swap R/B del framebuffer,
ver SANDBOX_LIMITACIONES #3 y HALLAZGO_UV_VFLIP.md #2A):

- `char_front.png`: iris 89 px + pupila 39 px en el centro exacto de la
  cabeza (y=69 vs centro geométrico y=69).
- `char_34.png`: iris 45 px. `char_rear.png`: 0 px (correcto, la cara solo
  mira a -Z).
- Capturas: `docs/verificacion/chars/v6/`.

## Lecciones de metodo (para descendientes)

1. **No confiar en el analizador visual para crops**: dos veces el zoom
   describio la region equivocada. El escaneo de colores por pixel
   (contando px por color objetivo con tolerancia) es deterministico y
   barato: usarlo primero.
2. **El limite de llamadas al analizador de imagenes por turno es finito
   (20)**: reservarlo para el veredicto final, no para explorar.
3. Hipotesis descartadas en el camino (no repetir): espejo U de RLSW
   (falso, el mapeo U es identidad), flip V del personaje (el V es
   correcto), textura mal pegada (el paste era correcto).
