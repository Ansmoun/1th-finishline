# PROPUESTA P4 — Elenco final (~8 de los 21 VRMs) con roles (borrador de ALFA, pendiente de veredicto)

P4 es tarea (HUMANO). ALFA deja material de decision verificado:

- **Hoja de contactos con los 21 retratos renderizados** (todos con textura,
  verificado por pixeles): `docs/verificacion/retratos/contact_sheet.png`.
- **ACTUALIZACION (sesion activa 2026-12-06, tarde)**: hoja regenerada con la
  variante de retrato que ahora usa el juego (lo6000, P1/#14):
  `docs/verificacion/retratos/contact_sheet_lo6000.png` — es la calidad REAL
  que vera el admin en dialogos. Regenerable con
  `python3 tools/chars/portraits_sheet_regen.py` (un proceso por VRM; ver nota
  de RLSW abajo).

## Candidatos propuestos (8) y sus roles

Los 7 del guion H3 (`docs/PROPUESTA-H3-GUION.md`) mas uno de reserva:

| Rol en el juego | VRM (id) | Estado licencia (docs/personajes/vroid_hub/DESCARGAS_ADMIN.md) |
|---|---|---|
| Protagonista (rio) | 1017081504982463872 | con credito obligatorio |
| Rival principal Akagi (rin) | 8861982719771861728 | con credito obligatorio |
| Amigo/reclutador (kai) | 1483167862239011394 | con credito obligatorio |
| Organizadora del meet (megumi) | 1620000625477528222 | con credito obligatorio |
| El mito del Mundo (ren) | 1671762933147905481 | con credito obligatorio |
| Mecanica del taller (yuna) | 1747537329115334711 | con credito obligatorio |
| Liga nocturna, arco final (jun) | 2531419525577818593 | con credito obligatorio |
| Reserva / rival extra | 8385614449951240169 | sin credito (segun tabla) |

Los 13 VRMs restantes quedan de reserva para P3 (remapeo hablante->VRM
definitivo). La colision detectada (1620000625477528222 usado como megumi y
como Mao Kirishima en rivales.txt) se resuelve en P3.

## Nota tecnica: RLSW y el pool de 128 slots de textura (solo headless)

Bajo PLATFORM_MEMORY (renderer software RLSW), `UnloadModel` NO recicla los
slots del pool de texturas (evidencia: ids de textura 2->50->86 tras
load/unload/load en `/tmp/m4`-equivalente; pool de 128 slots
`RLSW_MAX_TEXTURES`): el 3er modelo cargado en un proceso renderiza SIN
textura (silueta blanca). afecta a los harnesses headless y al smoke, no al
build de escritorio (GL real, sin pool). Por eso `portraits_sheet` se ejecuta
un proceso por VRM. Si el admin quiere, el fix de raiz es parchear rlsw.h
(reciclado de slots) o limitar los modelos VRM vivos simultaneos a 1 en
portrait.c (propuesto, no aplicado para no condicionar el modo animado).
