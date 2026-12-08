
# assets/fonts — Fuentes

| Archivo                        | Autor                          | Licencia | Fuente |
|--------------------------------|--------------------------------|----------|--------|
| Rajdhani-Bold.ttf              | Indian Type Foundry            | OFL 1.1  | https://github.com/google/fonts/tree/main/ofl/rajdhani |
| ChakraPetch-BoldItalic.ttf     | Cadson Demak (Chakra Petch)    | OFL 1.1  | https://github.com/google/fonts/tree/main/ofl/chakrapetch |
| ChakraPetch-SemiBoldItalic.ttf | Cadson Demak (Chakra Petch)    | OFL 1.1  | https://github.com/google/fonts/tree/main/ofl/chakrapetch |

Las licencias completas van en `OFL.txt` (Rajdhani) y `OFL-ChakraPetch.txt`.

Rajdhani-Bold es la fuente de cuerpo/HUD vía `UIText`/`UIMeasureText`;
Chakra Petch Bold Italic es la fuente DISPLAY (títulos, logo, encabezados)
vía `UITextDisplay`/`UIMeasureDisplay` de `src/ui_core.c` (carga perezosa
con fallback a Rajdhani si el archivo no está). Norma: `docs/CONTRATO-UI.md`
(jerarquía de 4 niveles) y style-guide `docs/PROPUESTA-UI-ARCADE2000.md`.
