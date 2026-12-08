
# assets/fonts — Fuentes

| Archivo           | Autor                | Licencia | Fuente |
|-------------------|----------------------|----------|--------|
| Rajdhani-Bold.ttf | Indian Type Foundry  | OFL 1.1  | https://github.com/google/fonts/tree/main/ofl/rajdhani |

La licencia completa va en `OFL.txt`. Rajdhani-Bold se usa como fuente de
HUD/menús vía el wrapper `UIText`/`UIMeasureText` de `src/ui_core.c`
(carga perezosa con fallback a la fuente por defecto de raylib si el
archivo no está).
