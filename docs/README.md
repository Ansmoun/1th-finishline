# docs/ — Índice de documentación

Estructura uniforme. **Regla: un tema = un documento.** Antes de crear un
archivo nuevo aquí, mira si el tema entra en uno de estos. Los hallazgos
técnicos nuevos van como sección nueva en `TECNICAS.md`, no como archivo suelto.

| Documento | Qué es | Cuándo actualizarlo |
|---|---|---|
| `DECISIONES.md` | Veredictos del administrador y estado de líneas (qué está aprobado, qué cerrado) | Con CADA veredicto visual o de dirección |
| `PLAN-PRODUCTO.md` | Documento operativo maestro: etapas, criterios de producto, lista maestra de tareas y reparto ALFA/BRAVO | Con cada tarea nueva o cambio de reparto |
| `HOJA_DE_RUTA.md` | Mapa de estado (A/B/C/D) y orden de ataque; manda `PLAN-PRODUCTO.md` | Al cerrar o descubrir bugs/features |
| `TECNICAS.md` | Hallazgos técnicos del sandbox: limitaciones, Blender headless, UV, contorno/toon, pipeline VRM→GLB | Con cada hallazgo técnico nuevo (sección nueva) |
| `HANDOVER_MAPA_GUNMA.md` | Metodología del mapa (Gunma 1:1): datos, fórmulas y protocolo de trabajo del mundo | Al avanzar el pipeline del mundo (cola de tareas superseda: ver PLAN-PRODUCTO) |
| `MUNDO_ABIERTO.md` | Diseño del mundo abierto (plan BRAVO, prototipo 1 tile) | Al avanzar el diseño del mundo |
| `SISTEMAS.md` | Sistemas no-gráficos: save INI versionado, economía, records | Al cambiar save/economía/records |
| `REPO_PESO.md` | Presupuesto de peso del repo y qué se puede subir | Antes de subir assets grandes |
| `ai-skills/` | Agent Skills vendorizadas (MIT): guías hechas para IA, úsalas antes de improvisar (p.ej. `blender-agent-skills` para 3D) | Al vendorizar una skill nueva |
| `PROPUESTA-*.md` | Propuestas de la IA a veredicto del admin (P2 toon, P4 elenco, U1 fuente, H3 guion, H4 economía) | Al crear/actualizar una propuesta; un doc canónico por veredicto |
| `PLAYTEST-CHECKLIST-Q6.md` | Lista de verificación del playtest del admin, ordenada por los 6 criterios de §1 | Con cada tarea nueva que añada pre-checks |
| `NOTAS-PARA-BRAVO.md` | Hallazgos y peticiones cruzadas ALFA→BRAVO (ganchos, bugs de frontera) | Al encontrar algo que necesita mano de BRAVO |
| `PRESUPUESTO-CEL847.md` | Presupuesto de rendimiento del Celeron 847 y mediciones | Con cada medición nueva de frame |

Histórico de sesiones y postmortem: `ia-read/reportes/` y
`ia-read/POSTMORTEM-2026-12-04.md`. Veredictos antiguos ya condensados en
`DECISIONES.md`; los renders de verificación fueron borrados por orden del
administrador (2026-12-04) — el conocimiento quedó en `TECNICAS.md` y
`DECISIONES.md`.
