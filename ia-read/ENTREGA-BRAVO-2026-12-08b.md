# ENTREGA BRAVO — 2026-12-08b (sesión 7h30m, rama vibe/bravo-1207b)

Continuación de la jornada 2026-12-07b (ver `ia-read/ENTREGA-BRAVO-2026-12-08.md`):
ruta B1-B7 ya cerrada; esta sesión trabajó en **B7+ (auto-objetivos)** con el
conjunto lluvia (M12) como hilo conductor. Todos los commits en español, con
verificación (build.sh 0 warnings + japon_test TODO OK + phys_test TODO OK +
smoke 25 s exit 124) y A/B numérico documentado en
`docs/verificacion/mundo/b7/DELINEADORES.md`.

## 1. Tareas hechas (commits de esta sesión, en orden)

1. **`4523d06` — C2×M12: el rival modera la marcha con lluvia**. En `RivalTick`
   (src/japon.c:1998), tras fijar `vTarget` por curva/sondas y ANTES del
   rubber-banding (así la prudencia es base y el rubber-banding actúa encima):
   `vTarget *= 1.0f - 0.22f * JaponRainLevel();` — mismo factor que el tráfico
   (patrón de `JaponTrafficTick` src/japon.c:1421).
2. **`b287a31` — check determinista en japon_test** ("rival: la lluvia modera
   la marcha (C2xM12)"): teletransporta a los 3 rivales a la misma parrilla
   fija (s=900+12·i; `JaponRivalTeleport` resetea velocidad vía
   `RivalRespawn`), ticka 300×0.016 s por pase y compara la mediana de
   velocidad final seco vs lluvia: **seco 16.7 m/s vs lluvia 12.9 m/s**.
   Colocado al FINAL del test (tras C2/C4/J3): la primera versión, antes del
   bloque C2, rompía "rivales avanzan con física" (0.9 m en 2 s; los rivales
   quedaban en s=900 atascados; reubicado: 17.3 m en 2 s).
3. **`29f9658` — C5×M12: A/B por píxel de las luces del tráfico bajo lluvia
   diurna** (pendiente de la jornada anterior, que solo tenía trazo de gate).
   Nuevo modo `trafico` en tools/captura_japon.c (cámara 40 m detrás del coche
   0 del tráfico, apuntando 10 m por delante: los warm frames de Shot avanzan
   la sim y el coche llega al punto de mira). Con lluvia 0.7/hora 12:
   **6 px de color EXACTO de piloto de posición (26,34,255) en 2 blobs
   separados 19 px (dos pilotos traseros); seco: 0 px** (carcasa apagada
   (28,26,26)/(70,70,71)). El run rojo de y=279 idéntico en ambas = barrera
   estática. Capturas `luces_trafico_{lluvia,seco}.png`.
4. **`16027f6` — B7: reflejo cálido de las farolas en los charcos**
   (`PuddleGlowDraw`, llamado tras `DelinReflectDraw`): replica la selección de
   charcos del horneado (cubo ≥ 2, frontera s/13, hash s·5.13, presencia
   hp&3==1, off5/pa5/pb5, `SideNormal` + `RouteHalfIdx`) y, si hay farola
   (s_furn kind 0) a < 8 m, dibuja quad cálido (255,200,120) alpha 80·onF a
   y=LIFT+**0.115** (por ENCIMA del charco de luz de la farola a +0.10; con
   +0.067 el depth del pool lo ocultaba). A/B aislado (binario sin la llamada):
   **1917 px cálidos** (quad principal 1353 px (46,46,42)→(69,94,108); lóbulo
   564 px (49,65,58)→(71,107,119)); seco noche: sin parche (41,86,88).
   Capturas `charco_glow_{noche,sin,seco}.png`.
5. **`05b2d8c` — DESCARTADO AO de terreno bajo delineadores**: `DelinAOPositions`
   (selección idéntica al horneado) + AO radio 0.7/factor 0.25 en BuildChunk
   lod0 → 5206 px estables pero en FRANJAS verticales (3-10 × 50-116 px):
   la separación de vértices del terreno (~1-2 m) no puede representar un AO
   de 0.7 m (triángulos de talud alargados = artefacto). Revertido; mismo
   criterio que el descarte e8e0ced.
6. **`a53157c` — B7 (M12): spray de agua tras los coches NPC** (`SprayDraw`,
   tras `PuddleGlowDraw`): con lluvia ≥ 0.45, 2 cubos translúcidos
   gris-neutro (208,214,220, alpha 22+56·k) tras el eje trasero de cada coche
   del tráfico (no aparcado, spd > 6) y cada rival (absVel > 6), a 2.4 m
   detrás, y+0.30; cull 120 m. Trazo DBG (eliminado): lluvia 0.7 → 91 draws,
   seco → 0. A/B por píxel NO concluyente (~19k px de ruido de partículas
   enmascaran ~1300 px del spray). Captura `spray_trafico.png`.
7. **`3ec6a54` — B7 (M12): agua en las cunetas con lluvia**
   (BuildEarthworksChunk): tira azulada (34,40,52) horneada sobre el fondo de
   la cuneta (h+0.18..h+0.62, y=vía+0.09/terreno+0.11) con cubo ≥ 2. Trazo
   DBG: 150 quads con lluvia, 0 en seco. A/B por píxel no aislable (el color
   final va modulado por la textura del atlas y el look mojado global
   enmascara la tira). Captura `cuneta_agua.png`.
8. **`145b4f0` — B7: desgaste asimétrico de las rodadas en curva**
   (BuildRibbonChunk): en curvas (r < 60 m, misma cuerda P[i-2]..P[i+2] que los
   delineadores) la franja del carril INTERIOR lleva un factor extra ×0.94
   (total ×0.827 vs ×0.88 del pulido base). A/B en SECO (determinista):
   horquilla 12h **6082 px oscurecidos, delta -(4.5,4.5,4.7)** = el 6 % esperado
   sobre el tinte, en franjas alargadas; touge 279 px (solo curvas); rectas
   intactas. Captura `rodada_interior.png`.
9. **Barrido de regresión visual al cierre** (commits 16de635/145b4f0): capturas
   estándar en SECO HEAD vs ref — touge/town/horquilla **0 px distintos**;
   town2 3 px (fase de semáforo por GetTime, benigno). B7+ no alteró ninguna
   vista estándar en seco.
10. **[Descarte] reflectantes de chevrones de noche (`ChevReflectDraw`)**:
    implementado con el patrón de pases nocturnos y medido A/B nocturno
    determinista (horquilla 22h seco, nuevo vs ref 145b4f0): el ref YA tiene
    784 px de la familia del núcleo (los paneles ya brillan de noche por el
    mínimo de brillo 130 del material, src/japon.c:6929-6931) y el pase solo
    añade ~106 px netos con diff total de 309 px de SIGNO MIXTO (los cubos
    pequeños ocultan parcialmente las placas ya emisivas). Veredicto:
    REDUNDANTE con el clamp existente; revertido a 145b4f0 antes de commitear
    (documentado en DELINEADORES.md).
11. **`c82efba` + `10db2c4` — filmo de agua en rodadas: probado y REVERTIDO**.
   La medida inicial ("23.8k px aclarados de día") era CONTAMINADA por
   partículas: con control limpio (mismo binario sin filmo, dos runs a
   12h/0.7/touge) el suelo de ruido es 23,269 px y con-vs-sin-filmo 22,624 px
   → señal indistinguible de día; de noche real pero marginal (153 px).
   Revertido y corregido en el diario.

## 2. Medias / puntos de anclaje (file:line, HEAD 10db2c4)

- `RivalTick` lluvia: src/japon.c:1998-1999 (`vTarget *= 1.0f - 0.22f * JaponRainLevel();`)
- Tráfico lluvia (patrón original): src/japon.c:1421
- `PuddleGlowDraw`: src/japon.c (~3263-3339), llamada en ~7031
- `SprayDraw`: src/japon.c (~3141-3205), llamada en ~7032
- Agua de cunetas: src/japon.c dentro de `BuildEarthworksChunk` (~4663-4690)
- Gate luces tráfico: src/japon.c:6837 (`nightF > 0.35f || s_rainLevel > 0.55f`)
- Modo `trafico` del capturador: tools/captura_japon.c (~177-215)
- Check rival-lluvia: tools/japon_test.c (bloque "C2xM12" al final, antes de free(rs))

## 3. Decisiones sin veredicto (para el admin)

- **Tinte retroreflectivo de señales** (3769a69, jornada anterior): sin efecto
  en RLSW (el shader no multiplica por difuso); se mantiene, reversible en 1 línea.
- **Cubos de lluvia**: charcos, agua de cunetas y filmo usan el umbral
  `(int)(s_rainLevel*4) >= 2` (lluvia ≥ 0.5). Si el admin quiere lluvia ligera
  con charcos, bajar a ≥ 1 (coste: más quads horneados).
- **Spray NPC (a53157c)**: verificación COMPLETADA al cierre — A/B nocturno
  binario-contra-binario a lluvia 0.5 (22h, vista trafico): con-vs-sin 29.0k
  px diff>18 vs suelo de ruido del mismo binario 20.6k px (+40 %, delta medio
  positivo; región del coche 831 vs 672 px). Señal real pero sutil, coherente
  con alphas 22-78; se mantiene tal cual (DELINEADORES.md). El A/B exacto a
  lluvia 0.7 sigue siendo imposible (partículas saturan la vista).
- **Agua de cunetas (3ec6a54)**: sigue verificada solo por trazo (150 quads);
  el A/B por píxel exacto no es posible en RLSW (textura del atlas multiplica
  el color de vértice + partículas). En GL real del admin leerán el color
  exacto especificado.
- **Factores de pedrizas** (d40aeb3): 0.62/0.12 ruido + 0.52/0.20 pendiente,
  calibrados a ojo con numpy; ajustables.

## 4. Lecciones de la sesión (para el próximo BRAVO)

- **Refrescar SIEMPRE `/tmp/cap_notar` tras cada commit que toque japon.c** y
  además verificar QUÉ binario capturó cada PNG (el ref se refrescó en
  background entre capturas y confundió una medida).
- **El ruido de partículas de lluvia escala con el nivel**: a 0.7 de día en
  touge son ~23k px (diff>18); NINGÚN A/B de día con lluvia es fiable sin
  suelo de ruido medido con DOS RUNS DEL MISMO BINARIO en la misma
  hora/nivel/vista. De noche el ruido cae a ~centenares de px.
- **Trazo DBG > píxel** cuando la feature es pequeña o está modulada por
  textura: gate + conteo de draws/quads horneados es evidencia sólida y
  barata (patrón usado en C5, spray, cunetas).
- **El depth de los quads dinámicos importa**: un brillo a y+0.067 bajo el
  charco de luz de farola (y+0.10) queda OCULTO; ir siempre por encima del
  pase anterior (+0.115).
- **La malla de terreno no admite AO de radio < ~2 m** (separación de
  vértices 1-2 m): los AO pequeños se convierten en franjas de triángulos.
- **El color de vértice horneado sale multiplicado por la textura del atlas**
  en RLSW: las familias exactas hay que buscarlas tras estimar la textura
  (o verificar por trazo).

## 5. Propuestas pendientes de veredicto del admin (acarreadas)

- M3 asfalto (recomendación A+B), M4 regiones, M9 look
  (`ia-read/PROPUESTA-M4-REGIONES.md`, `ia-read/PROPUESTA-U7-RESULTADOS.md`).
- town2 inalcanzable desde el menú (requiere decisión de ALFA/menu).
- **Semáforo determinista** (propuesta nueva): `SignalDraw` usa `GetTime()` de
  pared (src/japon.c:3114) → única fuente de no-determinismo de las capturas
  en seco (3 px en town2). Hacerlo determinista requiere un acumulador de
  tiempo de sim alimentado por `JaponTrafficTick` y VERIFICAR que el tick se
  llama en todos los modos con semáforos visibles (si no, la fase congelaría
  en rojo). No tocado al cierre por riesgo de comportamiento.

## 6. Objetivos auto-asignados (B7+) — todos cerrados y verificados

1. C2×M12 lluvia-rival (4523d06) + check determinista (b287a31)
2. C5×M12 A/B por píxel de luces de tráfico con lluvia + modo `trafico` (29f9658)
3. Reflejo de farolas en charcos (16027f6)
4. [Descarte] AO terreno bajo delineadores (05b2d8c)
5. Spray NPC bajo lluvia (a53157c)
6. Agua en cunetas (3ec6a54)
7. [Descarte] Filmo de rodadas (c82efba revertido en 10db2c4, con corrección
   metodológica documentada)
8. Desgaste asimétrico de rodadas en curva (145b4f0)
9. Barrido de regresión visual al cierre (0-3 px en seco)
10. [Descarte] Reflectantes de chevrones de noche (redundantes con el clamp
    de brillo nocturno de los paneles; revertido sin commit)

## 7. Ganchos para ALFA

- `JaponRivalSpeed(i)` (include/japon.h:114) ahora responde claramente a la
  lluvia (−22%): si el HUD de duelo muestra velocidad del rival, el dato ya
  "cuenta la historia" de la prudencia bajo tormenta.
- Los pilotos de posición del tráfico encienden con lluvia intensa de día:
  si ALFA quiere parpadearlos o atenuarlos con el cubo de lluvia, el gate está
  en src/japon.c:6837.
- El spray (`SprayDraw`) y el glow de charcos (`PuddleGlowDraw`) son pases
  independientes: se pueden afinar o desactivar con un solo if.
- Archivos de ALFA intocados (hud.c, menu.c, garage.c, vinyl.c, save.c,
  economy.c, anim_vrm.c, dialog.c, capitulos.c, main.c, audio_sys.c).

## 8. Estado de verificación al cierre (código 0170c7d; solo commits de docs
después)

- `RAYLIB_BASE=/workspace/raylib RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh`:
  0 warnings, binario generado.
- `japon_test`: TODO OK (0 fallos) — incluye el check nuevo C2×M12.
- `phys_test`: TODO OK (0 fallos).
- Smoke 25 s: exit 124 (warnings conocidos de PLATFORM_MEMORY).
- Árbol limpio, todo pusheado a `origin/vibe/bravo-1207b`; verificado que la
  rama NO toca ningún archivo de ALFA.
- Ref `/tmp/cap_notar` refrescado a HEAD y validado (touge seco 12h: 0 px
  distintos contra el binario del repo).
