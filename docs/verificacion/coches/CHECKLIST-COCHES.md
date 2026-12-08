# E1 - Checklist de aceptacion por coche (auditoria visual)

Fuente: `tools/cars/coche_audit.c` (render por la ruta real del
juego) + `tools/cars/verifica_coches.py` (analisis numerico).

Criterios: texturas (0 px magenta), visible (>15k px), cristal
(meshes glass > 0), interior (meshes int > 0), ruedas (>= 4).

| # | coche | texturas | visible | cristal | interior | ruedas | notas |
|---|-------|---------|---------|---------|----------|--------|-------|
| 0 | evo9 | Y | Y | Y | Y | Y | interior parametrico |
| 1 | brz | Y | Y | Y | Y | Y | - |
| 2 | sr_xz | N | Y | Y | Y | Y | magenta=94 px (quirk RLSW 15.1) |
| 3 | sr_sz | Y | Y | Y | Y | Y | interior parametrico |
| 4 | sr_s8 | Y | Y | Y | Y | Y | interior parametrico |
| 5 | sr_fn | Y | Y | Y | Y | Y | interior parametrico |
| 6 | sr_lk4 | Y | Y | Y | Y | Y | interior parametrico |
| 7 | sr_hi | Y | Y | Y | Y | Y | - |
| 8 | sr_y7 | Y | Y | Y | Y | Y | interior parametrico |
| 9 | sr_360 | Y | Y | Y | Y | Y | - |
| 10 | sr_3S | Y | Y | Y | Y | Y | interior parametrico |
| 11 | sr_CT | Y | Y | Y | Y | Y | - |
| 12 | sr_FM | Y | Y | Y | Y | Y | - |
| 13 | sr_N1 | Y | Y | Y | Y | Y | interior parametrico |
| 14 | sr_S1 | Y | Y | Y | Y | Y | interior parametrico |
| 15 | sr_TC6 | Y | Y | Y | Y | Y | - |

**Resultado: 15/16 cumplen los 5 criterios.**
