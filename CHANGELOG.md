# CHANGELOG — 1th-finishline

Formato: tipo de tarea + resumen. Ramas de trabajo IA: `vibe/alfa`.

## [0.4.0-alpha] — sesión de trabajo autónomo ALFA (día 2)

### PERSONAJES
- P1: variantes VRM optimizadas (21 × 2 LODs, 870k → 150k tris; regenerables con `tools/chars/vrm_optimize.py`).
- P5: diálogos con máquina de escribir y retratos idle/talking.
- P6: rivales con identidad (loader data-driven `rivales.txt`, frases de reto/victoria/derrota; nombres PROPUESTA).

### UI / PANTALLAS
- U4: telemetría real F1 (G-G, slip por eje, transferencia de carga, inputs).
- U11: opciones extendidas (volúmenes master/motor/efectos + música, FOV, brillo).
- U5: TALLER completo (`GAME_STATE_GARAGE`): pestañas rendimiento/carrocería/vinilos/rines, compra con dinero, stats instalado vs candidato, etapas aplicadas a la física.
- U6: menús con identidad: carretera nocturna pseudo-3D por código, iconos geométricos, transición de fundido.
- U8: selección de pista con miniaturas por fila y dificultad coloreada; selección de coche con barras de stats comparativas.
- U9: tutorial/onboarding en la primera carrera (5 pasos, persistente, saltable con T).
- U10: gamepad en menús y conducción.
- U12: minimapa/GPS general en carrera.

### HISTORIA
- H1+H6: sistema de capítulos data-driven (`assets/data/capitulos.txt`) con disparadores (record/dinero/vueltas), intros al completar y progreso persistente; escenas provisionales cap1–cap4.
- H2: eventos sandbox por datos (`assets/data/eventos.txt`): duelo, reto de tiempo, entrega; recompensa única con toast.
- H4: PROPUESTA de economía balanceada (`docs/ECONOMIA-PROPUESTA-H4.md`) — pendiente de aprobación.

### AUDIO
- A1: música procedural (loops menú/carrera, bus propio; PROPUESTA pendiente de aprobación).
- A4: ambiente por región (grillos/viento en touge, viento en montaña).
- A5: sonidos de UI (navegar, confirmar, atrás, cobrar).

### CALIDAD
- Q2: save robusto — 3 slots con meta, checksum FNV-1a con backup `.corrupt`, versionado, selector en OPCIONES, test permanente `save_q2_test`.

## [0.3.0-alpha] — sesión anterior ALFA

- U1 (fuente Rajdhani OFL, PROPUESTA), U2, U3, U4, U7, U13, P1, P5, P6, H6 parcial, A2/A3 parciales.

## [0.2.0-alpha] — primer bloque ALFA

- Smoke headless verde, U13 escalado, A2 revisión SFX, U3/U4 base.
