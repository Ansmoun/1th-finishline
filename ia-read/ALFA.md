> **HISTÓRICO — NO ES TU MISIÓN (ACTUALIZACION-2026-12-05).** Esta fue la misión de una
> sesión ANTERIOR llamada ALFA (extracción de assets de VDrift/SR). Esa dirección fue
> CANCELADA: está PROHIBIDO portear/converter coches de otros juegos. Si eres la IA ALFA
> de la sesión vigente, tu misión es `docs/PLAN-PRODUCTO.md` §2-§3 (cara y progresión).

# ALFA — Extracción e integración de assets (7 h 20 min)

Rama: `vibe/alfa-assets-<slug>`. PR: draft nuevo desde `main`/`vibe/touge-assets`.
Lee PRIMORDIAL.md primero (§0 ANTES que nada, y el POSTMORTEM-2026-12-04).
Tienes 7 horas con 20 minutos: corta por bloque horario, pushea todo.

> **ESTADO 2026-12-05:** las tareas P0 de este documento (1-4: diagnóstico
> UV F7, escala+cámara, regeneración de los 5 coches VDrift, fixes SR) ya
> están COMPLETADAS — ver `ia-read/reportes/2026-12-04-ALFA.md`. No las
> re-trabajes. Tu cola vigente es `ia-read/ALFA-PENDIENTES.md` (misiones
> M1-M5); este documento queda como referencia de fuentes, convenciones y
> criterios de aceptación.

## Misión

Extraer TODO el material aprovechable de VDrift, Stunt Rally y otros proyectos
libres, e integrarlo al juego con licencias documentadas. Incluye terminar los
coches que el usuario tiene marcados como rotos.

## Inventario de fuentes (verificado en sesiones previas)

- **VDrift data** (GPL): 5 coches JOE en el SVN (espejo git si existe) — TL2
  (AE86), XS (S2000), M3 (E30 M3), NS (R32), M7 (RX-7 FD). Cada coche trae:
  `body00.png` (+ `-misc1.png` = propiedades de material, NO albedo),
  `glass.png`, `interior.png`, `oem_wheel.png`, **`brake.png`** (piloto de
  freno), **`reverse.png`**, y **`engine.wav`** (sonido de motor real).
- **Stunt Rally data** (CC0/CC-BY/CC-BY-SA, 27 coches Ogre): ES, SX, XZ, SZ,
  S8, FN, LK4, HI, OT, TU, TW, HR, MO, O, U6, U8, UV, V1, V2, V3, Y7, BV, BE,
  FR4... con previews en `data/cars/_previews/`. En tracks de SR hay decor
  (árboles, postes, banderas) y en su repo hay texturas genéricas reutilizables.
- Ya existe infraestructura propia: `tools/cars/convert.py` (Ogre→GLB y
  JOE→GLB), `check_glb.py`, harness `carsnap`.

## Lista de tareas priorizada

**P0 — cerrar lo que el usuario ya validó como roto:**
1. H0-H1: cerrar el diagnóstico UV (`docs/HALLAZGO_UV_VFLIP.md`): toggle F7
   `uvFlipV` en el shader del coche + test carsnap3 con marcadores de mundo.
   El veredicto del usuario manda. NO regenerar coches antes de esto.
2. H1-H1.5: escala del coche (~4.4 m) y cámara de persecución más cerca en
   `src/model.c`. Capturas antes/después.
3. H1.5-H3.5: regenerar los 5 coches VDrift con la convención resultante:
   rines espejados por lado, bake de `brake.png` como piloto trasero, luces
   frontales/pilotos compuestas en el bake, cristales opacos ahumados del
   tamaño correcto (brz). Tabla de veredictos al día.
4. H3.5-H5: SR rotos: FN (remap UV [-1,1] + CAR_PAINT verde), S8 (textura por
   material-name + remap; recuperar paragolpes/zócalo/unión de cristales),
   XZ (llantas negras + luces), SZ/LK4 (detalles blancos→oscuros).

**P1 — nuevos assets:**
5. H5-H5.5: reemplazar las naves sr_v1/sr_v3 por 2 coches reales de SR (HI,
   OT, TU, TW...). Actualizar `src/model.c` (solo entradas, sin reordenar),
   LICENSES.md y avisar a BRAVO del cambio de catálogo.
6. H5.5-H6.5: **sonidos**: `engine.wav` por coche de VDrift con pitch por RPM
   en `src/audio_sys.c` (procedural queda como fallback); explorar SR data
   para skid/viento/colisión. Si el WAV falla, no romper el audio actual.
7. H6.5-H7: **decoración**: extraer de SR tracks los árboles/postes/vallas
   útiles (low-poly, textura horneada) a `assets/decor/` con LICENSES; avisar
   a BRAVO qué decoración existe para su mundo.

**P2 — si sobra tiempo (solo con licencia verificable):**
8. Sprites de personajes anime 2D (para UI/pantallas): buscar SOLO fuentes
   con licencia explícita (OpenGameArt, Kenney-estilo, itch.io CC0 con
   enlace). Documentar autor+licencia+enlace por archivo.
9. Fuentes de texto (OFL/CC0) para reemplazar la fuente por defecto en HUD/menús.
10. Elementos de HUD (marcadores, agujas, marcos) de packs CC0.

## Criterios de aceptación

- Todo GLB pasa `tools/cars/check_glb.py` y carga en el juego (smoke 25 s).
- Todo asset nuevo tiene fila en su LICENSES con fuente+autor+licencia.
- Nada se decide por renders del sandbox sin el veredicto UV de la H0-H1.
- Al cierre: galería carsnap de todos los coches en `docs/verificacion/` y
  reporte final (horas, hecho, condición) según PRIMORDIAL #2.3.

## Si terminas todo y aún quedan horas

Aplica PRIMORDIAL #2.11: auditoría completa del repositorio + nuevos
objetivos de pulido (ejemplos en tu dominio: revisar consistencia visual de
todos los GLB con el veredicto UV cerrado, completar el inventario de
sonidos/decoración que quedó corto, unificar LICENSES de todas las carpetas
assets/, galería de contacto actualizada de todo el catálogo). Deja los
nuevos objetivos en tu reporte para validación del administrador.
