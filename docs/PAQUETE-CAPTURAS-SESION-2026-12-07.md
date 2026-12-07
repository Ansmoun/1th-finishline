# Paquete de capturas de la sesion 2026-12-07 (ALFA)

Capturas headless (RLSW, el sandbox intercambia R/B: en tu maquina se ven los
colores correctos). Todas a 960x540, 1280x720 y 1920x1080 salvo las marcadas.
Objetivo: revision visual rapida de todo lo nuevo de la jornada.

## HUD en carrera (docs/verificacion/sesion_1207/)
- `hud_*.png` — HUD base tras U2 (linea de pista dentro del panel de vuelta,
  J1 sectores en vivo bajo la vuelta).
- NOTA 2026-12-07 tarde: todas las capturas HUD fueron regeneradas tras el
  fix de UIAnchor con doble escala (`docs/VERIFICACION-FIX-UIANCHOR-HUD.md`):
  a 640x360 el panel de drift y el velocimetro estaban cortados por el borde
  derecho y a 1280x720 el panel de drift flotaba fuera de sitio. Añadidas
  `hud_min_sprint_640x360`, `hud_drift_640x360` (drift en la resolucion
  minima) y `hud_min_640x360` regenerada.
- `hud_sprint_*.png` — con meta de sprint armada (J4) y panel de objetivo.
- `hud_drift_*.png` — panel nuevo de drift (A7 #29): puntos, ANG + multiplicador
  xN.N escalado por color, CADENA (segmentos, segundos) y BANCO en creditos.

## Garaje (docs/verificacion/sesion_1207/)
- `garage_*.png` — pestana CARROCERIA.
- `garage_pintura_*.png` — pestana PINTURA (A5 #25): paleta por region
  carroceria/interior, persistente por coche.
- `garage_rines_*.png` — pestana RINES (A5 #26): rin montado desde otro coche.

## Otros
- `hud_japon_*.png` — HUD en pista Akagi con el minimapa enriquecido en
  contexto de carrera (sin panel de resultados para verlo completo).
- `dialogo_1280x720.png` — dialogo con retrato VRM optimizado (A6: carga
  lo16000/lo6000 por defecto, precarga en DialogUiLoad).
- `uisnap_extras` — EXTRAS/OPCIONES (eventos, vinilos, rebinding, volumenes).
- `extras_min/` — las 9 subpantallas de EXTRAS/selección a 640x360 (escala
  mínima 0.667): footers verificados por píxeles, sin cortes. NOTA: el usage
  es `uisnap_extras <dir> <w> <h>` (dir primero); con los args en otro orden
  hace InitWindow(w,0) y segfaulta en RLSW (puro harness, no afecta al juego).
- `docs/capturas/minimapa_akagi.png` — minimapa de Japon enriquecido (A9):
  ruta, POIs (taller dorado/reunion celeste/salida verde), tiendas (naranja),
  semaforos (violeta), leyenda y jugador.

## Verificacion automatica relacionada
- `build/minimap_align` (en CI): acople minimapa<->mundo 95/95 (100%).
- `docs/VERIFICACION-MINIMAPA-17.md` — metodo y veredicto de #17.
- `docs/personajes/veredicto15/capturas/` — 60 capturas de los 15 VRM
  indeterminados (4 vistas por personaje) para el veredicto del admin.
