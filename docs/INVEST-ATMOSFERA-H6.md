# INVESTIGACIÓN H6 — Atmósfera: niebla, noche REAL y faros (ALFA 2026-12-12)

Documento de investigación + parches sugeridos para BRAVO. Nada de esto
se editó en territorio BRAVO: los parches son propuestas con código.

## Estado REAL del sistema (verificado en código, no a ojo)

- **Ciclo día/noche**: `JaponSkyPalette(hours, &sky, &ambient, &night)`
  (src/japon.c:2735) da cielo/luz ambiental/factor noche como función de
  la hora. El reloj AVANZA solo a 12x (`s_clockAuto`, salida 17.5 h):
  una corrida de 10-15 min atraviesa tarde dorada → anochecer → noche.
  La carrera rápida puede congelarlo con `JaponSetClockAuto(false)` o
  fijar hora con `JaponSetTimeOfDay` (API existente en include/japon.h).
- **Niebla**: VA HORNEADA en vertex color (`FogColor`, src/japon.c:2854).
  Curva: t = (d-60)/(s_fogDist-60), `s_fogDist = d*0.45` con suelo de
  400 m (src/japon.c:7540); +25% en altura > 650 m; densidad extra con
  lluvia (`t *= 1 + 0.95*s_rainLevel`, medido con A/B de capturas: 0.08%
  de píxeles con 0.45). El objetivo de color es una BRUMA CLARA (85%
  bruma 196,204,224 + 15% cielo), no el cielo puro (de noche el negro
  no se lee como niebla). Cambiar hora o cubo de lluvia bumpa
  `s_envVersion` y rebakea chunks con presupuesto de 2 por frame.
- **Noche percibida**: el admin ya validó la progresión (veredicto #20:
  hora fija 20.5 h leía como noche perpetua). Farolas con quad
  perceptible de noche (japon.c:3325, 1 quad por lámpara).
- **Faros del coche (ALFA, ya en main.c/car.c)**: `CarLightsDraw`
  deriva nightF de `JaponSkyPalette` (B8/#30) y dibuja UN quad alargado
  de luz sobre el suelo (pool 5.2x13 m, alpha 74*nightF+18) + emisivos
  horneados en el GLB. Coste: 2-4 cubos + 1 quad por coche.

## Técnicas de los clásicos (referencia)

| Técnica | Dónde | Coste | Siente como |
|---|---|---|---|
| Cono falso en el suelo (quad alargado) | GTA1/2, Outrun-like | 1 quad | luz "pegada" al asfalto, lee inmediatamente |
| Billboard/flare aditivo en el faro | GT clásicos, Initial D | 2 billboards | brillo del punto de luz, visible a distancia |
| Luz proyectada en geometría (vertex lighting) | PS1/PS2 (Gran Theft Auto 3 bajo) | recolorear vértices bajo el cono | lo que "recibe" la luz se ilumina de verdad |
| Light pool con textura radial suave | NFSU | 1 quad + textura | transición sin bordes duros |

## Recomendación para 1TH (presupuesto Celeron)

1. **Mantener el quad** (ya implementado, barato) pero con textura
   radial (como el humo de `drift_fx.c`) para matar el borde duro del
   pool rectangular: coste idéntico (1 quad), lectura mucho mejor.
2. **Añadir 2 flares aditivos** en los anclajes de faro
   (`CAR_ANCHOR_FRONT` de model.h ya da posición/normal) con
   `DrawBillboard` y blend aditivo, tamaño ∝ nightF: visible de noche a
   200 m, coste 2 quads. **APLICADO (ALFA)**: `CarFlaresDraw` en car.c,
   billboards desde `DrawScene3D` (main.c). NOTA de plataforma: en
   PLATFORM_MEMORY/RLSW `rlSetBlendMode` compila a no-op (rlgl usa API
   1.1) y el aditivo degrada a alpha — verificado con sondas numéricas
   (quad sólido 484 px vs quad texturizado 2 px; A==B con aditivo). Con
   GL real (CI) el aditivo sí funciona. El QA (tools/faro_flare_qa.c)
   mide el núcleo cálido sobre fondo nocturno: día=0, noche>40 px.
3. **La luz que RECIBE el mundo** es territorio BRAVO (horneado de
   vertex color): ver parche sugerido P1.

## Parches sugeridos a BRAVO (no aplicados)

### P1 — Pool de luz de los faros horneado en la vía (japon.c)

En `FogColor`/horneado de chunks, si nightF > 0.35, iluminar los
vértices dentro del cono de los faros del listener (el coche del
jugador). Pseudocódigo en el bake de chunk (`BuildChunk`, japon.c:6944):

```c
/* despues del color base del vertice: */
if (s_nightF > 0.35f) {
    float dxl = vx - s_lights[0].x, dzl = vz - s_lights[0].z;
    float along = dxl*s_lightsFwd.x + dzl*s_lightsFwd.z;   /* 0..13 m */
    float lateral = fabsf(dxl*s_lightsRgt.x + dzl*s_lightsRgt.z);
    if (along > 0.0f && along < 13.0f && lateral < 2.6f + along*0.35f) {
        float g = (1.0f - along/13.0f) * (1.0f - lateral/ (2.6f + along*0.35f));
        color.r = (unsigned char)fminf(255, color.r + 60.0f * g * s_nightF);
        color.g = ...; color.b = ...;
    }
}
```
API necesaria de ALFA: `TrackSetLights(Vector3 pos, Vector2 fwd, float
nightF)` (main.c ya llama `TrackSetListener(car->position)` cada frame;
el gancho iría al lado). Coste: 1 pasada por vértice SOLO en rebake
(no por frame). Rebake ya acotado a 2 chunks/frame.

### P2 — Flares aditivos de farola con nightF (japon.c:3325)

Los quads de farola ya existen; subirlos a blend aditivo
(`rlSetBlendMode(RL_BLEND_ADDITIVE)` alrededor del draw) cuando
nightF > 0.6 para que brillen de noche sin subir su alpha. Coste 0.

### P3 — Niebla por altura REAL en World (world.c)

`FogColor` de japon pondera altura (> 650 m, +25%). El Mundo no hornea
niebla por altura: usar `WorldTerrainNodeY(x,z)` (API QA existente)
con el mismo umbral 500 m para niebla de valle al amanecer (17-19 h):
t *= 1 + 0.35*(1 - altura/500) cuando nightF > 0.2. Coste 0 (horneado).

## Verificación propuesta (numérica, ya usada en la sesión)

- A/B de checksum de pantalla con/without P1 en noche (nightF 0.8):
  los vértices del cono deben subir +40..60 en canal r (sonda de
  vertex color en el bake, no captura).
- Farola aditiva: conteo de quads dibujados de noche <= lámparas cull
  120 m (budget ya medido en japon.c:3325).
