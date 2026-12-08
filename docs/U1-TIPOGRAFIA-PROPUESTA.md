# U1 — PROPUESTA de tipografía con identidad

**Autor:** IA ALFA · **Estado:** PROPUESTA pendiente de veredicto del admin
**Tarea:** PLAN-PRODUCTO §3 U1 — "Fuente nueva con identidad (hoy Rajdhani genérica
'feísima'): estilo arcade japonés, jerarquía tipográfica". Rotulada (IA propone →
HUMANO aprueba), así que aquí queda el abanico y la jerarquía; el admin elige.

---

## 1. Jerarquía tipográfica propuesta (independiente de la fuente elegida)

Siete roles, uno por contexto de pantalla. Lámina generada (con la fuente actual,
solo para tamaños/colores/espaciado): `docs/web/u1-jerarquia.png`
(herramienta: `tools/fontsnap.c`, regenerable con `tools/build_harnesses.sh`).

| Rol | Uso | Tamaño (a 960×540, escala con UIHudS) | Color |
|---|---|---|---|
| DISPLAY | Títulos de pantalla (menú, TALLER, EXTRAS) | 44 | rojo del marco |
| SUBTITULO | Estado/capítulo bajo el título | 22 | dorado |
| MENU | Opciones de lista | 26 | blanco/gris |
| HUD_NÚMEROS | Velocímetro, tiempo | 34 | blanco |
| HUD_ETIQUETAS | km/h, RPM, G-G | 18 | gris claro |
| CUERPO | Diálogos, fichas de coche/pista | 20 | blanco |
| MICRO | Moneda, récord, toasts | 16 | verde/gris |

Regla práctica: 3 tamaños grandes (44/34/26) + 3 pequeños (22/20/16) + etiquetas
de contexto a 14. Nada entre 27 y 33 salvo HUD. Implementación hoy: `UIText()`
ya centraliza todo el texto del juego (`src/ui_core.c:32`), así que cambiar de
fuente es tocar UN archivo; la jerarquía se puede hacer cumplir añadiendo
`UITextRole(ROL_*, x, y)` que resuelva tamaño+color por rol.

## 2. Candidatos (todos OFL; NO hay binarios nuevos en el repo hasta que el
admin apruebe uno)

| # | Fuente | Estilo | Cabe bien con | Riesgo |
|---|---|---|---|---|
| 1 | **Orbitron** (Bold/Black) | geométrica futurista, cuadrada | velocímetro y DISPLAY, muy "racing tech" | mala en CUERPO (ancha); usar solo DISPLAY/HUD |
| 2 | **Teko** (Bold) | condensada alta, muy económica | menús con muchas filas, HUD compacto | menos "arcade", más editorial |
| 3 | **Michroma** | ancha, look placa japonesa | títulos de capítulo, marcas de rivales | ilegible en tamaños pequeños; solo DISPLAY |
| 4 | **Saira Condensed** (SemiBold) | condensada deportiva moderna | reemplazo directo de Rajdhani en todo | identidad más genérica |

**Combinación recomendada (opción A):** Orbitron para DISPLAY + HUD_NÚMEROS,
Teko para MENU/CUERPO/MICRO. Dos TTF (~120 KB total), jerarquía clara:
"máquina" en los números, "humana" en el texto.
**Opción mínima (opción B):** Teko solo; cero riesgo de legibilidad, cambia la
cara del juego igualmente.

## 3. Plan de integración (tras veredicto, ~1 h)

1. Descargar las TTF de `github.com/google/fonts` (OFL) → `assets/fonts/` +
   fila en `assets/fonts/LICENSES.md`.
2. `ui_core.c`: segunda entrada de fuente `s_fontDisplay` + `UITextRole()`.
3. Sustituir los tamaños mágicos de DISPLAY/HUD por roles (búsqueda mecánica
   de `UIText(` en hud.c/menu.c/select.c/garage.c/dialog_ui.c/options.c).
4. Lámina antes/después con `tools/fontsnap.c` para el admin.

## 4. Lo que NO cambia

- Rajdhani-Bold se queda como fallback si falta el archivo (comportamiento
  actual de `ui_core.c:14-29`).
- El escalado U2/U13 (`UIHudS`) se respeta: los tamaños de la tabla son la base.
