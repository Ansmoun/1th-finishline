# U13 — Verificación de escalado de UI a resoluciones variadas

Fecha: 2026-06 (sesión ALFA). Herramienta: `tools/uisnap_multires.c`
(registrada en `tools/build_harnesses.sh`), un proceso por resolución:

```
RAYLIB_BASE=<raylib> RAYLIB_PLATFORM=PLATFORM_MEMORY sh tools/build_harnesses.sh
./build/uisnap_multires <w> <h> docs/verificacion/uisnap/ui
```

Resoluciones barridas: 640x360, 1024x576, 1180x560 (base), 1920x1080, 2560x1440.
Pantallas verificadas: EXTRAS (menú con campaña/eventos, la más densa) y OPCIONES.

## Método (sin display; PLATFORM_MEMORY + RLSW)

Análisis por píxeles con PIL (recordar: RLSW intercambia canales B/R, p.ej.
GOLD (255,215,0) se observa como (0,215,255)):

- Presencia de texto: píxeles claros (>=190 por canal) y dorados por imagen.
  Escalan con la resolución (EXTRAS ~2100-3330 px dorados; el texto existe en
  las 10 capturas; a 640x360 los tamaños 8-14 px antialiasean y hay menos
  píxeles de color puro, es esperable).
- Texto cortado: píxeles no-fondo en las 4 filas/columnas del borde. Los
  únicos son de fondo (degradado/viñeta de `UIDrawOptionsBackground` y la
  barra del pie `UIDrawFooter`), con extensión y colores coherentes con el
  fondo ((2,1,1)/(4,3,3) abajo en OPCIONES), no de glifos.

## Resultado

- 10/10 capturas con texto legible y sin cortes en bordes.
- La escala `UIHudS()` (clamp 0.55..2.0 sobre 960x540) y `UIGetScale()` se
  comportan bien en el rango probado; los elementos fijos (x=100 del menú
  EXTRAS) dejan margen sobrado incluso a 2560 de ancho.
- Capturas en `docs/verificacion/uisnap/` (commiteadas como evidencia).

Veredicto: U13 verificado sin regresiones; no se requieren cambios de código.
