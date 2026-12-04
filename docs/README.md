# docs/ — Índice de documentación

Estructura uniforme. **Regla: un tema = un documento.** Antes de crear un
archivo nuevo aquí, mira si el tema entra en uno de estos. Los hallazgos
técnicos nuevos van como sección nueva en `TECNICAS.md`, no como archivo suelto.

| Documento | Qué es | Cuándo actualizarlo |
|---|---|---|
| `DECISIONES.md` | Veredictos del administrador y estado de líneas (qué está aprobado, qué cerrado) | Con CADA veredicto visual o de dirección |
| `TECNICAS.md` | Hallazgos técnicos del sandbox: limitaciones, Blender headless, UV, contorno/toon, pipeline VRM→GLB | Con cada hallazgo técnico nuevo (sección nueva) |
| `ASSETS_INVESTIGACION.md` | Fuentes de assets con licencia compatible (investigación de coordinación) | Al incorporar o descartar una fuente |
| `INFORME_CARS_MIDPOLY.md` | Informe y catálogo de coches (VDrift/Stunt Rally → GLB) | Al cambiar el catálogo de coches |
| `MUNDO_ABIERTO.md` | Diseño del mundo abierto (plan BRAVO, prototipo 1 tile) | Al avanzar el diseño del mundo |
| `SISTEMAS.md` | Sistemas no-gráficos: save INI versionado, economía, records | Al cambiar save/economía/records |
| `ai-skills/` | Agent Skills vendorizadas (MIT): guías hechas para IA, úsalas antes de improvisar (p.ej. `blender-agent-skills` para 3D) | Al vendorizar una skill nueva |

Histórico de sesiones y postmortem: `ia-read/reportes/` y
`ia-read/POSTMORTEM-2026-12-04.md`. Veredictos antiguos ya condensados en
`DECISIONES.md`; los renders de verificación fueron borrados por orden del
administrador (2026-12-04) — el conocimiento quedó en `TECNICAS.md` y
`DECISIONES.md`.
