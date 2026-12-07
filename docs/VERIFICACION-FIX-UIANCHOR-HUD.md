# FIX UIAnchor con doble escala en el HUD (J5/U2/U3/U7) — 2026-12-07

## Hallazgo

`UIAnchor(ax, ay, dx, dy)` ya multiplica `dx`/`dy` por `UIHudS()`
(`src/ui_core.c:69-70`). Cuatro llamadas de `src/hud.c` le pasaban offsets
**pre-escalados** (anchos de panel ya multiplicados por `s`), así que el
desplazamiento quedaba escalado al cuadrado (`dx*s` con `dx ∝ s`):

| Sitio | Panel | Expresión bug |
|---|---|---|
| `hud.c:96` | vueltas (top-center) | `UIAnchor(0.5, 0, -w/2, 8)` con `w=252*s` |
| `hud.c:226` | velocímetro (U3) | `UIAnchor(1, 1, -14-(int)gs, -12-(int)gs)` con `gs=150*s` |
| `hud.c:286` | drift (J5) | `UIAnchor(1, 1, -14-pw, -12-(gs+34*s))` con `pw=252*s` |
| `hud.c:350` | resultados (U7) | `UIAnchor(1, 0, -14-w, 96)` con `w=300*s` |

A la resolución base 960×540 (`s=1.0`) el error es invisible — por eso las
verificaciones previas pasaron. Fuera de ella:

- **640×360** (`s=0.667`): panel de drift **cortado 46 px** por el borde
  derecho (borde derecho fuera de pantalla, multiplicador truncado);
  velocímetro cortado 24 px; panel de vueltas descentrado +28 px;
  panel de resultados desplazado 66 px a la derecha (cortado).
- **1280×720** (`s=1.333`): panel de drift desplazado al CENTRO de la
  pantalla (y=375..452 en vez de ~459..536) con su borde izquierdo flotando
  sobre la escena; velocímetro y resultados desplazados.
- **1920×1080** (`s=2.0`): errores ×4 en offset.

Medición hecha por scan de píxeles sobre capturas RLSW (borde RED del panel
post-swap = (55,41,230)); el modelo de visión falló 4+ veces hoy, no se usó.

## Fix

Pasar unidades base (la convención de los sitios correctos, `hud.c:48` y
`hud.c:516`), dejando que `UIAnchor` escale una sola vez:

- `hud.c:96` → `UIAnchor(0.5f, 0.0f, -126.0f, 8, &x, &y)`
- `hud.c:226` → `UIAnchor(1.0f, 1.0f, -164.0f, -162.0f, &ix, &iy)` (14+150, 12+150)
- `hud.c:286` → `UIAnchor(1.0f, 1.0f, -266.0f, -196.0f, &dx, &dy)` (14+252, 12+150+34)
- `hud.c:350` → `UIAnchor(1.0f, 0.0f, -314.0f, 96, &x, &y)` (14+300)

## Verificación post-fix (scan de píxeles, capturas en `docs/verificacion/sesion_1207/`)

Panel de drift (`hud_drift_hud_<res>.png`), bbox real vs esperado
(`x = W - 266*s`, ancho `252*s`, margen derecho `14*s`):

| Resolución | bbox medido | dx | margen der |
|---|---|---|---|
| 640×360 | (462,*)..(629,*) 168 ancho | -1 | 10 (exp 9) |
| 960×540 | (694,*)..(945,*) 252 | 0 | 14 (exp 13) |
| 1280×720 | (925,*)..(1260,*) 336 | -1 | 19 (exp 17) |
| 1920×1080 | (1388,*)..(1891,*) 504 | 0 | 28 (exp 27) |

- Resultados a 640×360: margen derecho 10 px, y=64 (exp `96*s`=64) ✓.
- Panel de vueltas a 640×360: borde izquierdo x=236 = `320-126*0.667` ✓ (centrado).
- Sin cortes en ninguna resolución; capturas regeneradas: `hud_*`,
  `hud_drift_*`, `hud_japon_*`, `hud_sprint_*` (960/1280/1920) y
  `hud_min_*`, `hud_min_sprint_*`, `hud_drift_min_*` (640×360).

## Verificación extra en el límite del clamp (2026-12-07)

A 2560×1440 la escala satura en `UIHudS() = 2.0` (clamp [0.55,2.0]).
`hud_drift_2560x1440.png`: bbox real del panel de drift (2028,1048) 504×116
vs esperada (2028,1048) 504×116 — dx=0, dy=0, margen derecho 28 px (esperado
27, redondeo). El fix se sostiene también en el límite superior de escala.

## Solape preexistente (no corregido, veredicto pendiente)

El panel de resultados en duelo mide 266 px (`hud.c:344-346`) desde y=96·s:
su borde inferior (362 a 960×540) tapa la fila superior del panel de drift
("DRIFT + pts", y=344..362) mientras el panel de resultados está visible
(~5 s tras cada vuelta). Ocurre TAMBIÉN a resolución base desde antes del
fix (a s=1 el drift panel siempre estuvo en 344..402). Opciones si molesta:
ocultar resultados al empezar a derrapar, o acortar el hold del panel.
Decisión del admin.
