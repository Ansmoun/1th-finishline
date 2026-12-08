# STYLE-GUIDE UI ARCADE 2000s — norma visual de referencia

Estado: VIGENTE (Hito 2, ORDEN-ALFA-2026-12-09). Toda pantalla nueva debe
respetar estas reglas. Norma padre: `docs/CONTRATO-UI.md`.

## Referencias (productos terminados, patrón no assets)

- **Initial D Arcade Stage 1-4** (gameuidb.com): títulos itálicos agresivos
  en dorado/ámbar sobre negro, bordes duros sin blur, bandas de color
  planas, subtítulos en tracking amplio.
- **Tokyo Xtreme Racer / Wangan Midnight**: negro + un acento cálido,
  barras laterales de estado, tipografía condensada en mayúsculas.
- Patrón extraído: UN acento cálido dominante (ámbar/dorado), negro
  profundo como base, geometría dura (rectángulos, muescas, bandas 2-6 px),
  itálica condensada para display, nunca sombras difusas.

## Paleta (hex)

| Rol | Hex | Uso |
|---|---|---|
| Base oscura | `#0A0A0E` | fondos de panel (`UI_BG_PANEL`) |
| Acento primario | `#FFB300` | logo, selecciones, marca, footer line (`UI_ACCENT`) |
| Acento claro | `#FFD65C` | núcleo superior del logo, hover (`UI_ACCENT_HI`) |
| Acento apagado | `#7A5500` | bordes de panel, divisores (`UI_ACCENT_DIM`, JAMAS texto: 2.7:1) |
| Texto secundario | `#B4821E` | etiquetas y ayuda sobre panel (`UI_ACCENT_SOFT`, 5.8:1) |
| Peligro | `#E10600` | SOLO salir/peligro/zona roja (`UI_DANGER`) |

Regla CONTRATO-UI §6: máx 2 acentos; el rojo nunca es decorativo.
Texto normal `#D9D9DE`, atenuado `#8A8A90` (~35% de énfasis al degradar).

### Colores semánticos funcionales (no cuentan como acento decorativo)

| Color | Semántica fija | Regla |
|---|---|---|
| `SKYBLUE` (raylib) | NITRO / estado frío / modo CONTRARRELOJ | solo junto a texto o forma (§6: el color nunca es único canal). Nunca para títulos ni decoración |
| `UI_DANGER` (rojo) | peligro / salida / zona roja | exclusivamente peligro |

## Tipografía (jerarquía de 4 niveles, CONTRATO-UI §1.5)

| Nivel | Fuente | Tamaño (base 960x540, escala `UIHudS`) |
|---|---|---|
| 1. Título de pantalla / logo | Chakra Petch Bold Italic (`UITextDisplay`) | 44-64 px |
| 2. Encabezado de sección | Chakra Petch Bold Italic | 20-24 px |
| 3. Nombre de ítem | Rajdhani Bold (`UIText`) | 22-24 px |
| 4. Descripción / ayuda | Rajdhani Bold | 11-13 px |

- La display SIEMPRE itálica, en MAYÚSCULAS, spacing = fontSize/12.
- Cuerpo (Rajdhani) nunca itálico, nunca display para listas.

## Logo (componente `UIDrawLogo` en src/ui_core.c)

1. Sombra dura negra desplazada (5.5% del tamaño, sin blur).
2. Cuerpo ámbar `#FFB300` + segunda pasada clara `#FFD65C` 4.5% arriba
   (gradiente de 2 pasos, estilo vinilo dorado Initial-D).
3. Banda de acento de altura 10% bajo el título con muesca triangular en
   `#FFD65C` (familia dorada; el rojo NO se usa en el logo: solo
   peligro, §6).
4. Subtítulo display blanco 92% debajo de la banda.

## Componentes canónicos

- **Lista de opciones** (`UIDrawOptionList`): panel `UI_BG_PANEL`, borde
  `UI_ACCENT_DIM`; ítem seleccionado = barra vertical ámbar 4 px + fondo
  ámbar 10-18% pulsante + flecha `>>` ámbar; ítem de salida usa `UI_DANGER`.
- **Título de pantalla** (`UIDrawTitle`): display ámbar + banda 4 px debajo.
- **Footer** (`UIDrawFooter`): banda negra 85% con línea ámbar superior y
  bloque rojo 6 px a la izquierda (firmas de esquina).
- **Diálogo modal**: panel `UI_BG_PANEL` con barra superior de 4 px del
  color de severidad (ámbar normal, rojo para salir).
- **Cinta superior del menú**: fondo ámbar, texto negro, filete 3 px en
  `#7A5500` (divisor; el rojo no decora, §6).

## Verificación (CONTRATO-UI §7)

- Capturas A/B con `tools/uisnap_menu`, `tools/uisnap_options` (1920x1080).
- Contraste numérico texto/fondo: ámbar `#FFB300` sobre `#0A0A0E` = ratio
  9.9:1; blanco 78% sobre negro ≥ 7:1 (cumple §6).
- Regeneración: `bash tools/build_harnesses.sh && ./build/uisnap_menu 1920 1080 out`.

## Muestras (regenerables, no se commitean PNGs: REPO_PESO regla 3)

- Menu: `./build/uisnap_menu 1280 720 /tmp/menu` — logo dorado 2 pasos +
  banda con muesca clara, cinta ambar con filete DIM, DANGER solo en el
  marcador del footer (300 px a 720p; auditoria 2026-12-08, ENTREGA
  S31/S32).
- Selector: `./build/uisnap_select 1280 720 fichas /tmp/sel` — setup de
  carrera rapida (MODO/HORA/CLIMA/TRAFICO) centrado, tono SOFT para
  texto secundario (CONTRASTE.md, S30).
- Fuente: `./build/fontsnap` (Chakra Petch Bold Italic OFL + Rajdhani
  Bold OFL).
