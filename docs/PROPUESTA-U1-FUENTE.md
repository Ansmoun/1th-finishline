# PROPUESTA U1 — Fuente con identidad (reemplazo de Rajdhani genérica)

Estado: **PROPUESTA pendiente de veredicto del admin** (U1 es
"IA propone → HUMANO aprueba"). No se ha tocado `ui_core.c` ni `assets/fonts/`.

Capturas comparativas (mismo texto de juego: HUD, velocímetro, menús con
acentos, diálogo, dígitos) en `docs/verificacion/u1_fuentes/`:

- `actual_rajdhani.png` — lo que hay hoy (referencia)
- `candidata_chakra_petch.png`
- `candidata_russo_one.png`
- `candidata_saira_condensed.png`

Generadas con `tools/u1_fontsnap.c <font.ttf> <out.png> <label>` (renderiza las
mismas líneas que el juego real dibuja, con los mismos codepoints de
`ui_core.c`).

## 1. Criterios

1. Sensación arcade/racing japonesa nocturna (identidad TXR/Initial D).
2. Jerarquía tipográfica: legible a 13-15 px (menús) y contundente a 40+ px (títulos, velocímetro).
3. Cobertura completa de los codepoints del juego (á é í ó ñ ü ¡ ¿ ° © — y ASCII): **verificado por cmap** con fontTools: las 4 candidatas, 0 glifos faltantes.
4. Licencia libre documentada (SIL OFL 1.1, permitida por Q5).
5. Un solo peso Bold carga igual que hoy (`LoadFontEx`, mismo pipeline).

## 2. Candidatas (todas SIL OFL 1.1, Google Fonts)

| Fuente | Densidad de trazo* | Sensación | Encaje |
|---|---|---|---|
| **Chakra Petch Bold** | 3717 px (línea acentos) | techno-racing, cortes angulares, estilo JDM | MUY ALTO: es literalmente una fuente de estética racing tailandesa/japonesa; mantiene legibilidad a 13-15 px |
| **Russo One** | 5741 px | bold racing europeo, muy pesada | ALTO en títulos/velocímetro; a 13-15 px empasta algo más |
| **Saira Condensed Bold** | 2173 px | condensada, sobria | MEDIO: pierde personalidad arcade; útil como fuente de datos/tablas |
| Rajdhani Bold (actual) | 3292 px | genérica "feísima" (queja del admin) | referencia a batir |

\* píxeles encendidos en la línea de acentos a 26 px (métrica de peso relativo).

## 3. Recomendación de la IA

**Chakra Petch Bold como fuente única del juego.** Es la que mejor combina
identidad racing japonesa con legibilidad en los tamaños pequeños que usa
nuestra UI (13-15 px en menús escalados). Si el admin quiere un look de
títulos más agresivo, el combo ideal sería Russo One para
títulos/velocímetro + Chakra Petch para el resto (dos `LoadFontEx`, cambio
pequeño en `ui_core.c`), pero propongo empezar por la única.

Origen y licencia:
- Chakra Petch: https://github.com/google/fonts/tree/main/ofl/chakrapetch (OFL 1.1, © Cadson Demak)
- Russo One: https://github.com/google/fonts/tree/main/ofl/russoone (OFL 1.1, © Jovanny Lemonad)
- Saira Condensed: https://github.com/google/fonts/tree/main/ofl/sairacondensed (OFL 1.1, © Omnibus-Type)

Verificación hecha: render con codepoints idénticos a producción (19 extra +
95 ASCII), 0 glifos faltantes por cmap, texto presente en las 8 líneas de la
malla en las 4 fuentes (análisis por píxeles, capturas RLSW con swap B/R).

## 4. Plan de aplicación (10 minutos, si se aprueba)

1. Copiar `ChakraPetch-Bold.ttf` (y `OFL.txt`) a `assets/fonts/`.
2. Cambiar la ruta en `ui_core.c:25` (`LoadFontEx("assets/fonts/ChakraPetch-Bold.ttf", ...)`); codepoints y espaciado (`fontSize/10.0f`) se mantienen.
3. Actualizar `assets/fonts/LICENSES.md` y `assets/data/LICENSES.md` si toca (Q5).
4. Re-capturar `uisnap_extras` x1 resolución para el registro y ajustar
   `UIMeasureText`-dependencias si alguna línea se desborda (los paneles
   miden con la propia fuente, así que el ajuste es automático).
5. Riesgo conocido: Chakra Petch es ~8% más ancha que Rajdhani a igual
   tamaño; las líneas más largas del juego (objetivo de PAUSA `%.36s`,
   cheat-sheet) tienen margen medido, pero se verificará con la malla
   multires del U13.

Veredicto necesario del admin: ¿Chakra Petch única, combo Russo One +
Chakra Petch, u otra candidata?

## 5. Jerarquía tipográfica (independiente de la fuente elegida)

Absorbido de docs/U1-TIPOGRAFIA-PROPUESTA.md. Siete roles, uno por contexto;
los tamaños son la base a 960x540 y escalan con `UIHudS` (U2/U13):

| Rol | Uso | Tamaño | Color |
|---|---|---|---|
| DISPLAY | Títulos de pantalla (menú, TALLER, EXTRAS) | 44 | rojo del marco |
| SUBTITULO | Estado/capítulo bajo el título | 22 | dorado |
| MENU | Opciones de lista | 26 | blanco/gris |
| HUD_NÚMEROS | Velocímetro, tiempo | 34 | blanco |
| HUD_ETIQUETAS | km/h, RPM, G-G | 18 | gris claro |
| CUERPO | Diálogos, fichas de coche/pista | 20 | blanco |
| MICRO | Moneda, récord, toasts | 16 | verde/gris |

Regla práctica: 3 tamaños grandes (44/34/26) + 3 pequeños (22/20/16); nada
entre 27 y 33 salvo HUD. Implementación: `UIText()` ya centraliza todo el
texto (ui_core.c:32), así que cambiar de fuente toca UN archivo (§4); para
hacer cumplir la jerarquía se puede añadir `UITextRole(ROL_*, x, y)` que
resuelva tamaño+color por rol.

Nota sobre el abanico anterior (Orbitron, Teko, Michroma): eran candidatos
de primera ronda sin render ni verificación de cmap; la ronda de la §2 los
sustituye por candidatas renderizadas y verificadas. Saira Condensed es la
única que pasa de una ronda a otra (sigue como opción sobria de datos/tablas).
