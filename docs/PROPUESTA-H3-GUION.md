# PROPUESTA H3 — Guion de la historia completa (borrador de ALFA, pendiente de veredicto)

H3 es tarea (HUMANO escribe; IA formatea). El admin esta DORMIDO, asi que ALFA
deja aqui un **borrador completo jugable** del arco, formateado en el motor de
dialogos existente (M4). Todo es reemplazable por el guion definitivo sin tocar
codigo: son datos.

## Arco propuesto (6 escenas, ya cargables por el sistema de capitulos)

| Escena | Capitulo (trigger) | Resumen | Eleccion del jugador |
|---|---|---|---|
| `assets/dialogos/intro.txt` | prologo (vueltas 1) | Kai recluta al protagonista para el meet nocturno; Megumi organiza y presenta el taller/economia | aceptar competir o solo mirar |
| `assets/dialogos/cap1.txt` | cap1 (record Mundo <= 240.0, corregido 2026-12-06) | Rin Akatsuki reclama su record; Yuna (mecanica) se presenta y avisa del taller | aceptar el reto (2 tonos) o rechazar |
| `assets/dialogos/cap2.txt` | cap2 (dinero >= 2500) | Megumi ofrece entregas; Ren Ozaki (el mito del Mundo) da un consejo | aceptar trabajo o solo correr; agradecer o picar a Ren |
| `assets/dialogos/cap3.txt` | cap3 (vueltas 6) | La noche del duelo en Akagi; Yuna da el tip tactico de la horquilla 3 | apuesta formal o solo cronometro |
| `assets/dialogos/cap4.txt` | cap4 (record Alpina 2 <= 300.0) | Nieve en Alpina: Rin y Kai; Jun Maekawa recluta para la liga nocturna | bajar juntos o aprender la trazada |
| `assets/dialogos/cap5.txt` | cap5 FINAL (liga 4/4, ver capitulos.txt vigente) | FINAL: ultima manga de la liga nocturna, cierre del arco con todo el elenco | dedicatoria del triunfo (2 finales de tono) |

Banderas del arco (`set =`): `ha_aceptado`, `rin_desafiada`, `megumi_trabajo`,
`ren_consejo`, `rin_duelo`, `rin_rivalidad`, `liga_invitacion`, `liga_ganada`.

## Elenco utilizado (solo VRM ya presentes en assets/characters/)

| Hablante | VRM | Rol propuesto |
|---|---|---|
| rio | 1017081504982463872 | protagonista |
| kai | 1483167862239011394 | amigo/reclutador (Kai Serizawa, rival de Alpina 1) |
| megumi | 1620000625477528222 | organizadora del meet |
| rin | 8861982719771861728 | rival principal (Rin Akatsuki, Akagi) |
| ren | 1671762933147905481 | Ren Ozaki, el mito del Mundo |
| yuna | 1747537329115334711 | mecanica del taller (Yuna Hazuki) |
| jun | 2531419525577818593 | Jun Maekawa, liga nocturna (arco final) |

## Conflictos pendientes del veredicto del admin

1. **Colision de retratos (P3)**: el VRM `1620000625477528222` se usa como
   "megumi" en dialogos Y como retrato de "Mao Kirishima" en
   `assets/data/rivales.txt`. Hay 21 VRMs; el remapeo definitivo es P3 (HUMANO).
   Herramienta para decidirlo: **EXTRAS - [V]** (galeria ELENCO, sesion activa
   2026-12-06): muestra cada VRM con sus asignaciones reales (rivales y
   dialogos) o SIN ASIGNAR, dentro del juego y con GL real.
2. Los nombres de rivales ya son PROPUESTA de la sesion anterior (ver
   `assets/data/rivales.txt`); el guion asume esos nombres.
3. El trigger de cap5 (`vueltas 12`) es ajustable en
   `assets/data/capitulos.txt` sin recompilar.

## Verificacion

- `build/dialog_check` (nuevo, en `tools/build_harnesses.sh`): valida TODAS las
  escenas de dialogo: enlaces `siguiente`/`opcion ->` a nodos existentes,
  hablantes sin retrato (aviso). Resultado: **6 escenas, 0 errores**.
- `build.sh` 0 warnings; smoke 25 s exit 124 (ok).
