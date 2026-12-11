# evo9 modular (peticion del admin: modularidad + carroceria blanca + luces)

Lamina: `lamina_evo9_modular.png` (6 paneles: aleron solo, rueda sola, coche
armado 3/4, frente con faros, frente sin modulo, trasera con pilotos).

## Que es

El `evo9.glb` original NO tiene nodo de aleron ni de luces: el aleron esta
fusionado dentro de `body_realtime` y las luces eran SOLO pintura de la
textura (por eso en el render toon se veian negras: nada emitia). Este
modulo lo desglosa en 4 GLBs en `assets/cars/evo9_modular/`, todos en
coordenadas de coche (montar = importar los 4 en el origen, sin offsets):

| GLB | Contenido | Notas |
|---|---|---|
| `evo9_body.glb` | carroceria + cristales + interior | pintura `paint_white` (0.92, 0.92, 0.94), sin textura de color |
| `evo9_wing.glb` | aleron (172 caras, 144 verts) | blanco, separado por criterio geometrico |
| `evo9_wheels.glb` | 4 ruedas + 4 pinzas | materiales/texturas originales |
| `evo9_lights.glb` | 2 faros + 2 pilotos | GEOMETRIA NUEVA, emisiva (faros blanco calido, pilotos rojo, strength 3.0) |

## Como se separo el aleron (por datos, no a ojo)

Sondas de vertices del `body_realtime`: el aleron vive en y=-2.1..-1.5,
z=0.35..0.75, x+-0.65 (blade en z~0.5, endplates hasta z 0.75); la tapa del
maletero esta en z<=0.33. Criterio de corte: caras con TODOS sus vertices en
y < -1.40 y z > 0.35. Las mallas se reconstruyen con `from_pydata` (sin
vertices sueltos: la version con bmesh dejaba 6202 verts fantasma y un bbox
de coche entero). El cuerpo queda con el hueco, tapado por el modulo al
montar.

## Luces: colocacion medida

- Faros: parachoques frontal plano en z=-0.46..0.06 (sonda por franjas x);
  cajas 0.34x0.06x0.15 en (x+-0.38, y=2.26, z=-0.02).
- Pilotos: cola real en y=-2.084 a la altura z=0.10 y fender bulge hasta
  y~-2.13 en x+-0.48; cajas 0.30x0.12x0.11 en (x+-0.48, y=-2.14, z=0.10)
  para salir proud del cuerpo. Nota: `primitive_cube_add(size=2.0)` con
  `scale=size/2` (con size=1.0 las cajas salian a media medida y quedaban
  enterradas).

## Verificacion por datos (A/B con/sin modulo de luces)

- Frontal: diff con-vs-sin modulo = 26193 px, brillo 156 vs 142, con 2
  clusters simetricos de faros.
- Trasera recta: 294 px rojos (R>150, G<90, B<90) en 2 clusters (x~259 y
  x~540, simetricos); SIN modulo: 0 px rojos.
- Camara frontal centrada (cx=0.499), coche abarcando el ancho.

## Reproducir

    blender -b --factory-startup -P modular_render.py -- build   # exporta los 4 GLBs
    blender -b --factory-startup -P modular_render.py -- wing|wheel|car
    MOD_NOLIGHTS=1 ... -- car    # variante sin modulo (A/B)

Veredicto estetico: SOLO del admin. Si aprueba, el siguiente paso es que el
motor cargue las piezas por separado (taller: cambiar aleron/ruedas/color
sin tocar el GLB base).
