# evo9 modular v2 (feedback del admin: 16/20 -> recolor selectivo + luces por textura)

Lamina: `lamina_evo9_modular.png` (6 paneles: aleron solo, rueda sola, coche
armado 3/4, frente con luces encendidas, frente sin emision, trasera).

## Correcciones respecto a la v1 (cubos prohibidos, todo-blanco)

1. **Recolor SELECTIVO en la textura**: naranja -> blanco (S->0.04, V se
   conserva para mantener sombras/AO) sobre `Image_0` (que era 48.3% naranja).
   Los grises, negros y demas zonas de la textura NO se tocan. Resultado
   medido en el render: naranja 0.01%, detalle de textura vivo (gradiente
   medio 1.10; el blanco plano de la v1 daba ~2% de oscuros, ahora 15.2%).
2. **CERO geometria de cubos**: el modulo `evo9_lights.glb` de la v1 esta
   ELIMINADO. Las luces salen de la textura pintada del coche.
3. **Luces por textura, toonizadas**: las luces del GLB original son lentes
   pintadas OSCURAS (sonda: V p50=0.00 en la zona de faros) -> por eso el toon
   las aplastaba a negro. Fix: mascara UV (`luces_mask.png`, 23204 px) que
   modula una EMISION con el color de la PROPIA textura (gamma 0.45 + x2.2,
   sin inventar colores): las lentes conservan su textura toonizada y se ven
   encendidas.

## Como se determino la mascara (por datos, no a ojo)

- Zonas: caras del mesh con posicion mundo en la caja de faros (y>2.05,
  -0.20<z<0.12, |x|>0.15) y pilotos (y<-1.95, 0<z<0.22) -> 474+554 caras.
- Lente = pixel OSCURO (V<0.45) dentro de esas zonas UV (el naranja brillante
  de la zona es carroceria de alrededor y SI se recoloriza).
- Orientacion: la rasterizacion UV vive en fila0=V0 y la textura en
  fila0=arriba; sin `np.flipud` la mascara muestrea puntos equivocados.

## Bugs de Blender encontrados y documentados

- `colorspace_settings` DESPUES de asignar pixels RESETEA el buffer a negro
  (verificado 4096 -> 0 px). Fijarlo ANTES.
- `from_pydata` no copia NI UVs NI slots de material: sin copiarlos el cuerpo
  sale con el gris por defecto de Cycles y sin textura (la v3 renderizaba
  "blanco" que era gris default con un solo texel).
- La via bmesh (v1) dejaba 6202 verts fantasma: quedarse con from_pydata +
  copia manual de UVs/materiales.

## GLBs en assets/cars/evo9_modular/ (coordenadas de coche)

| GLB | Contenido |
|---|---|
| `evo9_body.glb` | carroceria con textura recolorizada (`body_white` empaquetada) + cristales + interior |
| `evo9_wing.glb` | aleron (172 caras/144 verts), misma textura |
| `evo9_wheels.glb` | 4 ruedas + 4 pinzas, texturas originales |
| `luces_mask.png` | mascara de emision (uso del render toon; 1.76% de la textura) |

## Verificacion A/B (glow on vs MOD_NOGLOW=1)

- Frontal: 2596 px cambian, brillo 142 vs 38.
- Trasera: 161 px cambian, brillo 99 vs 61.
- Recolor: 0.01% naranja restante; recolor aplicado al 48.39% de la textura.

## Reproducir

    blender -b --factory-startup -P modular_render.py -- build
    blender -b --factory-startup -P modular_render.py -- wing|wheel|car|closeup
    MOD_NOGLOW=1 ... -- car    # A/B de las luces

Veredicto estetico: SOLO del admin.

## v2.1 (fix del "coche negro")

El recolor de la v2 escribia los canales RGB como si fueran HSV (out[2]=V
cuando 2 es el canal AZUL): recoloreaba el naranja a casi negro y el coche
salia negro. Fix: blanco neutro real (R=G=B=V conservado). Metrica que lo
destapo: luminancia de la ZONA DEL COCHE (no del frame entero, que el cielo
contaminaba): v0 aprobada mediana 157; v2 rota 35 (negro); v2.1 181 (blanco).
Glow A/B: frente 2652 px (brillo 41->142).

## v3 (feedback del admin: luces negras = cristal tapando)

El admin acerto: el mesh ES_glass TAPA las lentes pintadas (sonda: 26 verts
del cristal en la caja de faros, 16 en pilotos) y al toonizarlo quedo opaco
oscuro -> luces negras. Fix sin geometria nueva: en el shader toon del
cristal, nodo Geometry->Position + comparaciones por rango -> agujero
TRANSPARENTE solo donde el cristal cae dentro de las cajas de luces (y el
resto del cristal queda tal cual, opaco). Ademas el glow de las lentes subio
a gamma 0.40 x3.5 (frente A/B: 4540 px, brillo 49->189).

Dos variantes (GLASS_MODE):
- lights (default): cristal opaco + agujeros en luces -> MODELO 1.
- clear: cristal semitransparente (mix 0.70 con Transparent BSDF) e interior
  toonizado visible -> MODELO 2. Diff 3/4 entre variantes: 18494 px.

Capturas: lamina_2_modelos.png + modelo_1_opaco_{frente,34}.png +
modelo_2_transparente_{frente,34}.png
