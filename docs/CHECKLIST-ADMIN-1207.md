# Checklist de verificacion del admin — sesion 2026-12-07 (10-15 min, GL real)

Todo lo de abajo esta listo en la rama `vibe/alfa-1207` (PR #17). El sandbox
no tiene GL (colores R/B intercambiados); esto es lo que conviene mirar con
ojos reales, en orden de valor.

## 1. Veredicto visual de los 15 personajes (10 min, desbloquea el elenco)
- Abrir `docs/personajes/PAQUETE-VEREDICTO-15.md` con la tabla de metricas.
- Mirar `docs/personajes/veredicto15/capturas/` (4 vistas por personaje) o
  correr `./build/vrm_viewer --snap /tmp/snaps` tu mismo.
- Decidir QUEDA/DESCARTADO por personaje. Recomendacion interna: descartar
  Serika10th (90 draw calls, 152 MB texturas, 1.46 s de carga).

## 2. Musica: elegir candidato (2 min)
- `assets/audio/candidatos/` + comparativa `docs/PROPUESTA-A3-MUSICA-BACH.md`
  (BPM, RMS, costura). Los 3 estan renderizados y medidos; integrar el
  elegido en `MusicUpdate` (src/main.c:68) son ~10 lineas.

## 3. Balance del drift (1 min de lectura + veredicto)
- `docs/ECONOMIA-BALANCE-A7.md`: el multiplicador x1-x3 hace que una vuelta
  de drift moderada pague ~4.7x una de duelo limpia. 4 opciones de ajuste
  con una constante cada una. Sin veredicto, queda como esta.

## 4. Mirar en el juego (5 min)
- **Minimapa de Japon** (devMode F-keys o HUD en carrera): ruta, POIs
  (taller dorado / reunion celeste / salida verde), tiendas naranjas,
  semaforos violetas, leyenda. Captura de referencia:
  `docs/capturas/minimapa_akagi.png`; paquete completo en
  `docs/verificacion/sesion_1207/` (HUD base/sprint/drift/japon, garaje
  pintura/rines, dialogo, EXTRAS; 3 resoluciones + suelo 640x360).
- **HUD de drift (A7)**: entrar en drift y ver puntos, ANG + xN.N (color por
  fuerza), CADENA y BANCO.
- **Garaje**: pestanas PINTURA y RINES — la UI esta lista contra stubs
  (`src/alfa_stubs.c`); el render real espera el contrato BRAVO
  (`ModelSetPaintRegion`/`ModelSetWheelFrom`).

## 5. Decisiones que esperan tu palabra (resumen)
1. Veredicto 15 VRMs (paquete listo).
2. Candidato de musica (A3).
3. Balance del multiplicador de drift (A7).
4. Variante VRM por defecto: lo16000 (actual) vs lo6000.
5. U7: propuesta de BRAVO + respuesta de ALFA en
   `ia-read/PROPUESTA-U7-RESULTADOS.md` (cobro por posicion, overlay).
6. Licencia de Alan `3930719021866106395` (sin ficha).
7. coord #18 (BRAVO): hook `TrackGhostDelta` para "GHOST +0.42" en el HUD;
   sin el, esa linea de HUD no se hace.
