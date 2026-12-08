# Casas japonesas v3 — Blender headless + texturas horneadas

Lote de 3 casas sobre huellas OSM reales de Maebashi (mismos ways que v2),
construidas con Blender 5.0.1 como módulo `bpy` (headless, sin X server) y
**texturas procedurales horneadas a imagen** (bake Cycles DIFFUSE COLOR).
Responde al feedback del admin sobre v2: "muy genéricos, no hay texturas,
techos buggeados".

**APROBADOS por el admin y subidos**: `assets/decor/houses/{noka,kaya,machiya}.glb`.
Optimización de entrega: piezas fusionadas por material (1 malla + 1 textura
por material) → 5.9 MB → **1.1 MB total** (kaya 274 KB, noka 402 KB,
machiya 472 KB), misma geometría y tris.

## Las 3 casas (composiciones y estilos distintos)

| Casa | Way OSM | Estilo | Techos | Muro | Tris |
|------|---------|--------|--------|------|------|
| `noka` | 126783290 | Casa de labranza (minka shin-kabe) | gabled, kawara azul-gris con juntas + cumbrera ongi + alero 0.5 m | shikkui (estuco crema moteado) + postes de madera vistos + zócalo de piedra + engawa con en-bashira y hisashi | 388 |
| `kaya` | 740443604 | Casa de paja (kayabuki) | gabled, paja gruesa (0.42 m, alero 0.85 m) con hebras verticales + rodillos de cumbrera + cinchas de madera | tablas verticales oscuras + zócalo de piedra | 332 |
| `machiya` | 1055932717 | Casa de comercio urbana de 2 pisos | gabled kawara a 5.5 m | 2 pisos, celosía koshi completa en planta baja, shoji en altos, guarda de madera | 1656 |

Presupuesto cumplido (< 3000 tris/objeto), `check_decor.py` 3/3 OK, apoyo en
y=0, un primitivo por material, `baseColorTexture` embebida en los 3 GLB
(14 materiales texturizados en total, 0 colores planos salvo el papel shoji,
que también va horneado).

## Texturas (todas horneadas, ninguna color-plan)

- **kawara**: TexBrick con ladrillo 0.64×0.34 m, mortero oscuro 1.8 cm —
  filas de tejas visibles a distancia de juego.
- **kayabuki**: ruido 28 detalle 8 estirado vertical (hebras de paja) + color
  paja (0.33-0.55).
- **shikkui / mushiko**: ruido→rampa con contraste real (0.74→0.90), estuco
  japonés moteado.
- **madera**: Wave BANDS con distorsión (vetas), benigara oscuro.
- **piedra**: ruido→rampa 0.30→0.56 (zócalos).
- **shoji**: papel cálido horneado.

Técnica: material procedural → UV cube-project → `bake(DIFFUSE, COLOR)`
Cycles CPU 8 muestras, 512², margen 4 → imagen conectada a Base Color →
GLB con textura embebida. Cada objeto hornea con **copia propia del
material** (los materiales compartidos en serie contaminaban el bake:
el bake N+1 evaluaba la imagen del bake N, mayormente vacía → negro).

## Guías japonesas aplicadas

- Minka shin-kabe: entramado de madera con infill de shikkui, vigas
  benigara, engawa (porche) con columnas en-bashira y alero secundario
  hisashi sobre el engawa.
- Kayabuki: manto de paja grueso con cumbrera redondeada y cinchas.
- Machiya: koshi (celosía de madera) en fachada de planta baja,
  mushiko-kabe arriba, proporción 2 pisos sobre lote estrecho.
- Distribución de techos medida en gunma_buildings.osm (63% gabled,
  29% hipped) — los 3 prototipos usan gabled con cumbrera paralela al
  muro más largo real.

## Verificación

- `tools/decor/check_decor.py` 3/3 OK (388/332/1656 tris, y=[0,4.64/5.45/7.03]).
- Texturas embebidas verificadas por JSON del GLB (imágenes + baseColorTexture
  en todos los materiales) y por estadística de píxeles (mediana de píxeles
  iluminados por material).
- Ventanas/puerta verificadas por bounds del GLB tras corregir el cruce de
  ejes de `shoji_window` (estaban en la cara trasera).
- Cámara de render recalculada por proyección del bounding box y FOV
  (antes el encuadre llenaba el cuadro con el techo).
