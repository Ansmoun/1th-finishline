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
- `garage_tab{1,2,3}_min_640x360.png` — pestañas carrocería/vinilos/rines a
  640×360 (escala mínima), nuevas en esta sesión. Verificación por scan de
  píxeles: contenido en banda de bordes ≤1.6% (vs 44% del HUD, cuyos paneles
  se anclan a bordes legítimamente); márgenes proporcionales a la escala
  (derecha ~19 px ≈ 27·0.667, izquierda ~10 px); panel derecho completo con
  ~20 px de margen; footer íntegro. SIN CORTES (mismo método que destapó el
  bug de UIAnchor en hud.c:96/226/286/350).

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
- `options_min_640x360.png` — OPCIONES a 640×360 (nueva): bordes 0.1%, panel
  completo con margen propio, footer íntegro. El harness `uisnap_options` ahora
  acepta `<out> [W H]` (default 1180x560, sin cambios para usos existentes).
- `select_fichas_min_640x360.png` / `select_coche_min_640x360.png` — selección
  a 640×360 (nuevas): bordes 0.5% / 0.0%, sin cortes.
- `dialogo_min_640x360.png` — diálogo a 640×360 (nueva): bordes 0.0%, caja
  completa con ~10-20 px de margen, retrato y nombre de hablante íntegros.
- `pausa_min_640x360.png` — PAUSA a 640×360 (nueva, vía `uisnap_multires 640
  360 <prefix>`): bordes 0.1%, título + panel de 3 opciones + footer íntegros.
- `menu_min_640x360.png` / `menu_960x540.png` — menú principal (nuevas, con
  el harness `uisnap_menu` <w> <h> <prefix>, registrado en build_harnesses):
  bordes 14.4%/20.1% PERO idénticos proporcionalmente entre ambas escalas —
  el banner superior full-width, el footer y la pista inferior son por
  diseño; sin cortes.
- `docs/capturas/minimapa_akagi.png` — minimapa de Japon enriquecido (A9):
  ruta, POIs (taller dorado/reunion celeste/salida verde), tiendas (naranja),
  semaforos (violeta), leyenda y jugador.

## Verificación de bordes de garaje a escala mínima (2026-12-07)
- Escáner reutilizable: lum 40..230 en banda exterior w/60; mapa ASCII 64×36
  de contenido. `garage_min_640x360` 1.7%, `garage_tab1` 1.6%, `garage_tab2`
  1.1%, `garage_tab3` 0.9% — todo contenido identificado es título/pestañas/
  panel/footer con margen propio. Nada tocando el borde.

## Verificacion automatica relacionada
- `build/minimap_align` (en CI): acople minimapa<->mundo 95/95 (100%).
- `docs/VERIFICACION-MINIMAPA-17.md` — metodo y veredicto de #17.
- `docs/personajes/veredicto15/capturas/` — 60 capturas de los 15 VRM
  indeterminados (4 vistas por personaje) para el veredicto del admin.
