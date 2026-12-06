> **HISTÓRICO (ACTUALIZACION-2026-12-05).** Planificación de una sesión anterior, nunca
> ejecutada y absorbida por el trabajo posterior. No ejecutar nada de aquí. Plan vigente:
> `docs/PLAN-PRODUCTO.md`.

# Hoja de ruta — Absorción del trabajo fallido de ALFA (BRAVO, coordinador)

Análisis de `ia-read/ALFA-PENDIENTES.md`, del PR #12 (75 commits, 154 archivos,
abierto y sin fusionar) y del reporte `ia-read/reportes/2026-12-05-ALFA.md`.
**Estado: planificación. No ejecutar sin orden del admin.**

## Diagnóstico: qué falló realmente

1. **Nada quedó integrado.** El PR #12 con los sistemas M1-M5 (gzip loader,
   visor VRM, animaciones, garaje/tuning/llantas, vinilos, diálogos,
   retratos, créditos, save, CI) nunca se fusionó a main. Todo ese trabajo
   existe solo en `vibe/alfa-assets-9eecee`.
2. **Sin revisión de integración.** El PR toca `src/main.c`, `menu.c`,
   `model.c`, `build.sh`, `.gitignore` y añade CI — el mismo terreno del
   mundo abierto. Nadie verificó que conviva con el multi-tile de Gunma.
3. **Higiene de repo deficiente:** 42 capturas `a_*.png` tiradas en la RAÍZ
   del repo (deben vivir en `docs/verificacion/`).
4. **Deudas confesadas en su propio handover** (§3): cruce de licencias VRM
   contra `DESCARGAS_ADMIN.md`, modelos duplicados (2x "Male Free Model" de
   Hannah), decisión sobre Serika10th (31.9 MB, 83 meshes), fuente sin
   glifos CJK (los títulos japoneses salen como `?`).
5. **Hallazgo colgado de mi dominio:** `assets/tracks/mundo_thumb.png` no
   existe (Alfa lo detectó y lo dejó anotado — es un asset del mapa, mío).

## Fases (en orden, cada una con verificación antes de la siguiente)

### F0 — Auditoría de integración del PR #12 (1-2 h)
- Checkout de `vibe/alfa-assets-9eecee`, merge de main hacia la rama para
  detectar conflictos reales con el multi-tile.
- Build con `RAYLIB_BASE` + corrida de los harness propios: `wheeltest`,
  `tuning_restore_test`, `save_test`, `car_audit`, smoke 25 s.
- Revisión de `.github/workflows/ci.yml` y `build.sh` (que no rompan mi
  flujo: japon_test + check_decor).
- Limpieza: mover las 42 `a_*.png` de la raíz a `docs/verificacion/tuning/`.
- **Puerta de salida:** build 0 warnings, japon_test verde, harness verdes.

### F1 — Decisión de absorción (con el admin)
- Opciones: (a) fusionar el PR completo ya auditado, (b) fusionar por
  bloques (loader gzip + créditos + save primero; garaje/vinilos después),
  (c) rescatar solo piezas y rehacer lo roto.
- Veredictos del admin sobre capturas: modelo padre VRM (INVENTARIO_21.md),
  Serika10th entra/no, duplicados Hannah fuera/si.

### F2 — Cierre de deudas duras de Alfa (2-3 h)
- Cruce de licencias VRM 27/27 contra `docs/personajes/vroid_hub/DESCARGAS_ADMIN.md`
  → completar `CREDITS.md` (deuda de cumplimiento legal).
- Fuente con glifos CJK para créditos/diálogos (CC0: p.ej. Noto Sans JP
  subset) o normalizar nombres a romaji en pantalla.
- Verificar que el descompresor gzip del loader realmente maneja los 21
  modelos (test: cargar todos, contando meshes/tris contra INVENTARIO_21).
- Animaciones: clips externos en `assets/animations/` con fila de licencia
  (los .vrm de main NO se retocan — regla dura del admin).

### F3 — Absorción al mundo abierto (mi terreno, 3-4 h)
- Colocar las 3 casas v3 aprobadas en las ciudades del mapa (posicionamiento
  sobre huellas OSM reales, escala real, sin tocar invariantes §5).
- Generar `assets/tracks/mundo_thumb.png` desde el overview.u16 existente.
- Enganchar retratos/diálogos de Alfa con el contexto de Gunma (ikaho/
  shōtengai) si el admin aprueba el arco narrativo.

### F4 — Cierre de periferia (30 min + dictámenes)
- PR #3 (montañas TORCS + 47 coches PSX "para dictaminar"): pedir veredicto
  o archivar; NO fusionar sin aprobación.
- Ramas huérfanas sin PR: `vibe/akagi-*`, `vibe/bravo-world-open`,
  `vibe/car-physics-simcade-*`, `vibe/cars-asset-viewer-*` — listar estado
  y proponer archivo/borrado (solo con OK del admin).

## Regla transversal

Cada fase termina con: build verde + japon_test verde + check_decor de
assets + commit/push frecuente + capturas solo en `docs/verificacion/`.
Los VRM de main y los invariantes del pipeline (§5 handover) no se tocan.
