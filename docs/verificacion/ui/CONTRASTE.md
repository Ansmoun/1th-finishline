# Auditoria de contraste CONTRATO-UI §6/§7.3 (numerica, WCAG 2.x)

Metodo: luminancia relativa sRGB (formula WCAG) sobre la paleta real de
`include/ui_core.h`. Fondos: menu oscuro (10,10,14) y panel
`UI_BG_PANEL` (alpha 205) sobre el peor caso de mundo medio (60,60,65)
-> fondo efectivo (20,20,24).

| par texto/fondo | ratio | requisito | veredicto |
|---|---:|---:|---|
| UI_ACCENT (255,179,0) / menu oscuro | 11.01:1 | 4.5 | OK |
| UI_ACCENT / panel s/mundo | 10.24:1 | 4.5 | OK |
| RAYWHITE (242,242,242) / menu | 17.65:1 | 7.0 (HUD critico) | OK |
| RAYWHITE / panel s/mundo | 16.41:1 | 7.0 | OK |
| LIGHTGRAY 75% / panel s/mundo | 6.62:1 | 4.5 | OK |
| UI_ACCENT_HI (255,214,92) / menu | 14.14:1 | 7.0 | OK |
| UI_ACCENT (numeros HUD) / negro | 11.70:1 | 7.0 | OK |
| UI_ACCENT_SOFT (180,130,30) / menu | 5.79:1 | 4.5 | OK (nuevo) |
| UI_ACCENT_SOFT / panel s/mundo | 5.38:1 | 4.5 | OK (nuevo) |
| UI_ACCENT_DIM (122,85,0) / panel | 2.74:1 | 4.5 | FALLA como texto |
| UI_DANGER (225,6,0) / menu | 3.98:1 | 4.5 | FALLA como texto |

## Acciones

1. **UI_ACCENT_SOFT** añadido a `ui_core.h` (5.8:1): tono para texto
   secundario. `ACCENT_DIM` queda reservado a bordes/lineas (su uso
   real: garage.c, hud.c, menu.c, options.c, ui_core.c — todos
   rectangulos/lineas, permitido por contrato).
2. Unico texto en ACCENT_DIM encontrado: `select.c` linea "HORA/CLIMA"
   del setup de carrera rapida (F2) -> migrado a UI_ACCENT_SOFT.
3. **UI_DANGER no se usa como texto** en ninguna pantalla (grep sobre
   DrawText/UIText: 0 usos); solo marcador rectangular del footer
   (ui_core.c:436) y semaforo de peligro. El contrato reserva el rojo
   a peligro; el marcador es decision de diseño documentada (ENTREGA
   §21).

Verificacion: ui_test 0 fallos, select_setup_test TODO OK, build.sh
0 warnings. Fecha: 2026-12-08 07:40 UTC (sesion ALFA).

## Evidencia en captura (uisnap_select 1280x720, estado fichas)

- Escala s=1.333; linea "HORA/CLIMA" en y 157-189, x 67-1215.
- px del tono SOFT en captura (swap RLSW -> 30,130,180): 212
  (antes: 0 por definicion; el texto era DIM).
- ACCENT_DIM solo aparece en bordes de panel (661 px), como dicta
  la nueva regla.

## QA multi-resolucion de la linea de setup con TRAFICO (F2, 08:15 UTC)

- uisnap_select en 960x540, 1280x720 y 1920x1080 (estado fichas, evento
  armado): la linea "HORA [Y] CLIMA [C] TRAFICO [V]" queda CENTRADA en
  las tres (centro medido 480/640/960 = centro de pantalla), ancho
  proporcional (268/352/538 px) y sin recorte (derecha a 614/816/1229).
- Sin solape (CONTRATO-UI S4): el borde DIM del panel superior corre en
  y=118 (540p) y los glifos empiezan en y=121: gap 3 px constante en las
  tres resoluciones. La lista de pistas empieza en y>=134 (540p) /
  y>=179 (720p): sin contacto.
- Color de la linea: tono SOFT exacto (30,130,180 en captura RLSW);
  ACCENT_DIM solo en bordes (regla S6/S24).
