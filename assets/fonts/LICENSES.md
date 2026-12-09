
# assets/fonts — Fuentes

| Archivo                        | Autor                          | Licencia | Fuente |
|--------------------------------|--------------------------------|----------|--------|
| Rajdhani-Bold.ttf              | Indian Type Foundry            | OFL 1.1  | https://github.com/google/fonts/tree/main/ofl/rajdhani |
| ChakraPetch-BoldItalic.ttf     | Cadson Demak (Chakra Petch)    | OFL 1.1  | https://github.com/google/fonts/tree/main/ofl/chakrapetch |
| ChakraPetch-SemiBoldItalic.ttf | Cadson Demak (Chakra Petch)    | OFL 1.1  | https://github.com/google/fonts/tree/main/ofl/chakrapetch |
| Orbitron-ExtraBold.ttf         | Matt McInerney (Orbitron)       | OFL 1.1  | https://github.com/google/fonts/tree/main/ofl/orbitron |
| Teko-SemiBold.ttf              | Indian Type Foundry (Teko)      | OFL 1.1  | https://github.com/google/fonts/tree/main/ofl/teko |

Las licencias completas van en `OFL.txt` (Rajdhani), `OFL-ChakraPetch.txt`,
`OFL-Orbitron.txt` y `OFL-Teko.txt`. Orbitron y Teko se instanciaron estáticas
(pesos 800 y 600) desde las fuentes variables de google/fonts con
`fonttools varLib.instancer`.

Jerarquía tipográfica vigente (CONTRATO-UI §1.5, 4 niveles + roles):
- Rajdhani-Bold: cuerpo/HUD vía `UIText`/`UIMeasureText`.
- Chakra Petch Bold Italic: DISPLAY del logo vía `UITextDisplay`/`UIMeasureDisplay`.
- Orbitron ExtraBold: títulos de pantalla y cifras protagonistas vía
  `UITextTech`/`UIMeasureTech` (carácter "máquina" racing-tech, U1 opción A).
- Teko SemiBold: items de menú y listas vía `UITextMenu`/`UIMeasureMenu`
  (condensada alta, económica en filas).
Todas con carga perezosa y fallback a Rajdhani si el archivo no está.
Norma: `docs/CONTRATO-UI.md` y style-guide `docs/PROPUESTA-UI-ARCADE2000.md`.
