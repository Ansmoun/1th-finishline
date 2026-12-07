# PROPUESTA P22 — Paquete de ambientación (edificios, presencia, vida)

**Autor:** BRAVO (sesión 2026-12-07, tramo B10+)
**Estado:** PROPUESTA pendiente de veredicto del admin. **No se tocó código**
(mandato P4: "registro documental; NO tocar código hasta nueva orden"; la
ruta B10+ de ORDEN-BRAVO-2026-12-07 pide "capturas comparativas antes de
invertir").

## 1. Capturas (sandbox RLSW, 960x540, canales R/B intercambiados corregidos)

En `docs/verificacion/mundo/p22/` (mismo punto de vista, 13 m detrás y 34 m
delante sobre la vía, modo `punto` de captura_japon):

| Archivo | Lugar | Hora |
|---|---|---|
| `p22_ogo_dia_punto.jpg` | Ogo (JPN_TOWN 4899,9625) | 12.0 h |
| `p22_ogo_tarde_punto.jpg` | Ogo | 18.5 h |
| `p22_ogo_noche_punto.jpg` | Ogo | 21.5 h |
| `p22_mae_dia_punto.jpg` | Maebashi town2 (1118,20410) | 12.0 h |
| `p22_mae_noche_punto.jpg` | Maebashi town2 | 21.5 h |
| `p22_monte_dia_punto.jpg` | montaña (9594,4497, s≈15.9 km) | 12.0 h |

**Caveat de sandbox:** el renderer headless RLSW no ejecuta los shaders
custom (`s_bldShader`/JPN_BLD_FS, uNight). Lo que ves en noche aquí es la
capa vertex-color; el glow de ventanas y la niebla por shader NO quedan
reproducidos. El "no hay niebla / no se percibe la luz" del admin (#20) es
coherente con un fallo del shader en GL de escritorio y solo puede
confirmarse con captura_japon en su máquina.

## 2. Métrica objetiva de las capturas (numpy)

| Captura | % muros beige | % techo | % muy brillantes |
|---|---|---|---|
| ogo_dia | 0.21 | 1.26 | 0.22 |
| ogo_tarde | 0.21 | 1.20 | 0.18 |
| ogo_noche | 0.21 | 1.03 | 0.21 |
| mae_dia | 0.29 | 1.58 | 0.23 |
| mae_noche | 0.24 | 1.35 | 0.20 |
| monte_dia | 0.04 | 0.33 | 0.12 |

Lectura: **desde la carretera, los edificios ocupan menos del 2% del
encuadre incluso dentro de los pueblos.** El pueblo no se lee como pueblo:
se lee como carretera con manchas beige al fondo. Diversidad de color baja
(81-110 cuantizados de 16 niveles en toda la imagen). Esto es coherente con
el veredicto "mundo muerto".

## 3. Diagnóstico desde el código (hechos, no opiniones)

`EmitBuilding` (src/japon.c, llamado por BuildBuildingsChunk):

1. **Cajas extruidas sin textura**: los muros son color plano
   `(196+tint, 190+tint, 176+tint)` con `tint` de 5 bits (32 variantes)
   generado por un LCG **compartido y secuencial** (`static seed 777`):
   el color depende del orden global de emisión, no del edificio; dos
   chunks re-horneados en distinto orden cambian los colores (¿puede
   haber parpadeo entre rebakes? los chunks se hornear con la misma
   secuencia por chunk, pero el seed NO se resetea por chunk: verificar
   determinismo entre rebakes de noche/día — M6 invalida y rehornea).
2. **Sin UVs de muro**: `MB_Vert` sin coordenadas de textura → ningún
   atlas de fachada puede aplicarse sin tocar el formato del MeshBuilder.
3. **Techos**: un solo color `(104,94,88)` plano, sin parapeto, sin AC,
   sin tanques, sin variación.
4. **Ventanas (M5)**: solo edificios ≥5.5 m, solo las 2 aristas más
   largas, presupuesto 64 quads/chunk, y encendidas por shader
   (JPN_BLD_FS) — invisible en RLSW y posiblemente roto en GL real (#20).
5. **Presencia**: los edificios OSM están donde OSM dice (8671 en
   Maebashi), pero la vía no pasa por calles comerciales: el jugador ve
   el borde del pueblo, no calles con escaparates. M11 (detalle) es
   invisible a velocidad y a esa distancia.
6. **Árboles (#21)**: billboards png; en la captura de montaña aportan
   silueta pero sin coherencia de especie/escala (veredicto del admin ya
   recogido).

## 4. Propuesta de inversión (ordenada por impacto/coste)

| Paq. | Qué | Coste estimado | Impacto esperado |
|---|---|---|---|
| **P22a** | **Atlas de fachadas**: 1 textura 256² (zócalo oscuro, franja de plantas, variación) + UVs laterales por altura real en `EmitBuilding` (MB_VertUV ya existe). Sin nuevos draw calls ni regen de assets | 1 sesión BRAVO | El salto más grande: muros con lectura de planta baja/ventanas/vallado aunque sigan siendo cajas |
| **P22b** | **Techos**: 3 tonos por seed determinista del índice del edificio + parapeto perimetral + 1-2 cajas (AC/tanque) en techos >60 m². Presupuesto: ~40 tris/edificio, tope por chunk | media sesión | Silueta urbana creíble en vistas elevadas y espejos |
| **P22c** | **Props de calle runtime** (sin regen): postes de luz ya existen (M10); añadir señales de tienda (planos con atlas existente signs.png), hydrantes/vending como cajas de 1-2 tris lógicos en las 2 aristas de edificios pegados a la vía (d<24 m), presupuesto por chunk | 1 sesión | Primer plano con vida a 30-80 km/h |
| **P22d** | **Árboles #21**: evaluar catálogo low-poly (assets/decor) vs billboards multicapa; decisión con captura comparativa propia | 1 sesión + veredicto | Montaña/pueblos con coherencia |
| **P22e** | **Presencia urbana (regen)**: acercar/vías comerciales — requiere regen completa (build_japon → build_fine → cadena) y datos crudos; el fetch público funciona pero el cache `/workspace/akagi-cache` está desaparecido. Solo con orden expresa | alta | El que cambiaría "pueblo" de verdad |

## 5. Recomendación

Aprobar **P22a + P22b** (sin regen, coste bajo, impacto directo en el
veredicto "edificios horribles") y **P22c** como segundo pase. P22e solo
tras restaurar el cache de datos. #20 (luz/noche no percibida) NO se
arregla aquí: es un problema de shader en máquina del admin — pedir
captura_japon allí antes de invertir en más iluminación.

## 6. Nota de renderer (2026-12-08, BRAVO)

Las capturas nocturnas de este documento (p22_*_noche) SUBESTIMAN el tinte de
material: en la ruta GL 1.1/RLSW del sandbox, DrawMesh (rmodels.c:1474) fija
rlColor4ub(material.diffuse) pero los meshes con GL_COLOR_ARRAY (colores de
vertice horneados, como todos los chunks del mundo) lo IGNORAN en el pipeline
fijo; en GL 3.3 de escritorio material.colDiffuse es un uniform del shader y
SI multiplica. El look "noche = dia" de las capturas es artefacto del sandbox,
no del juego. La validacion visual del tinte (noche, lluvia/mojado) requiere
captura_japon en la maquina del admin. Lo que SI es fiel en sandbox: todo lo
horneado en colores de vertice (niebla, asfalto, marcas) y geometria.
