# PROPUESTA: Assets disponibles en OpenGameArt (barrido 2026-12-08)

Barrido automatizado de OpenGameArt (API de busqueda avanzada, verificacion de
licencia pagina a pagina). Criterio de inclusion: **solo CC0 y CC-BY** (veredicto
del admin 2026-12-08: OGA CC-BY autorizado). Todo lo CC-BY-SA/GPL/OGA-BY se
descarta y se lista al final para que nadie lo use por error.

Contexto tecnico del juego: raylib con pipeline GLB (`ModelLoadPreferred`),
renderer software RLSW en QA, musica WAV loop (90-120 s, 22050 Hz mono) con
costura perfecta (ver `docs/TECNICAS.md` y `docs/verificacion/musica/README.md`).

## 1. Coches 3D — resuelve el bloqueo #23 (trafico NPC)

BRAVO bloqueo el trafico por falta de coches CC0; estos packs lo desbloquean.

| Asset | Autor | Licencia | Formato | Encaje |
|---|---|---|---|---|
| [Free Low Poly Vehicles Pack](https://opengameart.org/content/free-low-poly-vehicles-pack) | rgsdev | CC0 | zip (render png incluidos) | Turismos low-poly, ideal trafico NPC |
| [Low Poly Vehicles Pack](https://opengameart.org/content/low-poly-vehicles-pack) | — | CC0/PD | blend + zip FBX | Vehiculos varios; requiere conversion |
| [Vehicles Assets pt1](https://opengameart.org/content/vehicles-assets-pt1) | — | CC0 | zip | Vehiculos sueltos |
| [LowPoly Public Transport](https://opengameart.org/content/lowpoly-public-transport) | — | CC0 | zip | Autobuses/camiones para el nucleo urbano (Pueblo de Ogo) |
| [Ultimate 3D Car Assets Pack](https://opengameart.org/content/ultimate-3d-car-assets-pack-w-interiors-and-animations) | — | CC0 | zip | Coches CON interiores y animaciones (volante/ruedas); candidata a coche jugador nuevo |
| [Racing Kit](https://opengameart.org/content/racing-kit) | Kenney | CC0 | zip 1.2 | Extension del car-kit ya usado (mismo lenguaje visual) |

**Nota de integracion:** los packs traen FBX/OBJ/blend, el juego consume GLB.
La conversion (Blender headless o similar) es paso previo obligatorio; el
car-kit Kenney actual ya entro convertido, mismo camino.

## 2. Personajes 3D (peatones, pilotos, celebracion en meta)

| Asset | Autor | Licencia | Formato | Encaje |
|---|---|---|---|---|
| [Animated Characters Pack](https://opengameart.org/content/animated-characters-pack) | Quaternius | CC0 | zip | Humanoides low-poly ANIMADOS (idle/walk/run); peatones del pueblo |
| [3D Human Parts Pack](https://opengameart.org/content/3d-human-parts-pack) | — | CC0/PD | obj + zip | Piezas sueltas (cabezas/cuerpos) para variar NPCs |

Complemento: los 21 VRM del admin (`docs/personajes/INVENTARIO_21.md`) siguen
siendo los protagonistas; estos packs cubren NPCs secundarios que hoy no existen.

## 3. Edificios (Pueblo de Ogo, valle)

| Asset | Autor | Licencia | Encaje |
|---|---|---|---|
| [Modular (3D) buildings](https://opengameart.org/content/modular-3d-buildings) | — | CC0 | zip modularBuildings; edificios modulares para densificar Ogo (hoy: 18 casas horneadas por BRAVO, patron FurnitureBuild) |

Descartado `Low Poly Houses` (Suburban Pack): **CC-BY-SA 3.0, no autorizada**.

## 4. Vegetacion y naturaleza (todo el monte de Gunma)

| Asset | Autor | Licencia | Encaje |
|---|---|---|---|
| [Nature Kit](https://opengameart.org/content/nature-kit) | Kenney | CC0 | zip 2.1; arboles/rocas/arbustos coherentes con el car-kit |
| [Low Poly Nature Pack](https://opengameart.org/content/low-poly-nature-pack-1) | Quaternius | CC0 | zip ultimate_nature_pack; bosque variado |
| [Low Poly Forest Pack](https://opengameart.org/content/low-poly-forest-pack) | devilswork.shop | CC0 | zip; arboles de bosque denso para el Akagi |

## 5. UI 2D (menus, HUD, iconos)

| Asset | Autor | Licencia | Encaje |
|---|---|---|---|
| [UI Pack](https://opengameart.org/content/ui-pack) | Kenney | CC0 | kenney_ui-pack.zip; botones/paneles/slices. Tintar a ambar #FFB300 (CONTRATO-UI rojo = solo peligro) |

## 6. SFX (el juego hoy casi no tiene efectos)

| Asset | Autor | Licencia | Encaje |
|---|---|---|---|
| [Racing Car Engine Sound Loops](https://opengameart.org/content/racing-car-engine-sound-loops) | — | CC0 | 6 loops WAV de motor a RPM escalonadas: base del audio de motor por velocidad |
| [SuperTuxKart Sound Effects](https://opengameart.org/content/supertuxkart-sound-effects) | equipo STK | CC0 | mp3 unico con derrapes, choques, motor, UI; recortar por marcas |
| [Car Engine Loop 96kHz, 4s](https://opengameart.org/content/car-engine-loop-96khz-4s) | — | CC-BY 3.0 | 7z; loop de motor alternativo de alta calidad |

## 7. Musica extra (rotacion del catalogo actual)

| Asset | Autor | Licencia | Encaje |
|---|---|---|---|
| [We Drove All Night — Game Soundtrack](https://opengameart.org/content/we-drove-all-night-game-soundtrack) | — | CC0 | 5 temas WAV estilo synthwave/drive; encaja con la linea nightdrive del catalogo |

## 8. Vacios honestos (no hay CC0 bueno en OGA)

- **Props japoneses** (torii, linternas, santuarios): OGA casi no tiene; el
  patron actual (geometria propia como hizo BRAVO con chevrones/W-beam) sigue
  siendo la via.
- **Billboards PSD/HTML5 y kits especificos de drift**: existir existir,
  pero bajo CC-BY-SA; fuera.
- **Fuentes**: la identidad ya esta cubierta (ChakraPetch, OFL, fuera de OGA).

## 9. Descartados por licencia (NO usar)

| Asset | Licencia real | Motivo |
|---|---|---|
| Low Poly Houses (Suburban Pack) | CC-BY-SA 3.0 | Copyleft no autorizado |
| Pixel Dungeons Set1 Props | CC-BY-SA 3.0 | Copyleft |
| Sci-Fi Racing Sfx | CC-BY-SA 3.0 | Copyleft |
| Dark (pheonton) | CC-BY-SA 3.0 | Copyleft |

## 10. Prioridad recomendada

1. **Coches de trafico** (#23, bloqueo activo de BRAVO): Free Low Poly
   Vehicles Pack + LowPoly Public Transport. Impacto directo en el Mundo.
2. **SFX de motor** (racing car engine sound loops, CC0): el juego no tiene
   audio de motor; 6 loops listos.
3. **Peatones** (Animated Characters Pack de Quaternius): vida en Ogo.
4. **Resto** (vegetacion, edificios, UI, musica extra): pulido, sin bloqueo.

## Metodo de verificacion

- Busqueda: `opengameart.org/art-search-advanced` con filtro por tipo
  (3D Art=10, 2D Art=9, Music=12, SFX=13) via Python urllib + User-Agent de
  navegador (curl bloqueado en sandbox; patron en ia-read/COMUNICACION.md).
- Licencia extraida del propio articulo del asset (iconos de licencia) y
  verificada manualmente en cada URL de este documento.
- Patron de alta de assets: reusar el flujo de `docs/verificacion/musica/`
  (original descargado + entrada en `assets/data/creditos.txt` + guard de CI
  `gen_creditos sin diff`).
