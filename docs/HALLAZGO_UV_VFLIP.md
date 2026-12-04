# Hallazgo en curso: convencion UV / flip V en los coches convertidos

Documento de estado de la investigacion del bug "texturas negras / rines al
reves" reportado en maquina real para los coches VDrift (ae86, s2000, e30m3,
rx7fd) y detalles en los SR. Leelo completo antes de tocar `tools/cars/convert.py`.

## 1. Hechos verificados (no repetir estos experimentos)

1. **Geometria, materiales, luz y binding OK.** GLB body-only de TL2 con
   textura solida: el render da 60% del color exacto (220,30,30), 0% negro.
   El problema NUNCA fue de carga del modelo ni de materiales.
2. **VDrift no voltea las texturas al cargar.** `src/graphics/texture.cpp`
   de VDrift (`LoadPNG` -> `glTexImage2D` directo, sin flip): fila 0 del PNG
   = v 0. Misma convencion que glTF. Por tanto la conversion correcta a GLB
   es **sin flip V** (coincide con lo ya dictaminado para SR en commit
   e3bb955: "el flip V de las UV sobraba").
3. **Shader CARPAINT de VDrift** (`shaders/gl3/gbufferfill.frag`):
   `albedo.rgb = mix(colorTint.rgb, albedo.rgb, albedo.a)`. La segunda
   textura del par en el .car (`*-misc1.png`) NO es albedo: es el mapa de
   propiedades de material (reflectividad F0 + gloss en alpha). El bake
   `paint*(1-a) + rgb*a` con alpha=255 en `convert.py::bake_paint_albedo`
   es la formula correcta.
4. **El sandbox RLSW muestrea V invertida respecto a glTF.** Test limpio
   body-only con textura gradiente (R=u, G=v, /tmp/snaps/bd_grad_34.png):
   - GLB UV: u mean 0.04, v mean 0.83.
   - Imagen renderizada: u mean 0.05 (identidad), v mean 0.13 (~ 1 - 0.83).
   Si esto se confirma (ver 2), **ningun render de sandbox sirve para juzgar
   la orientacion V de una textura**, salvo que se pre-flipee la UV solo
   para la verificacion (nunca commitear ese flip).
5. La evidencia anterior contradictoria ("V raster 0.11 vs GLB 0.83",
   test de mitades 52.9%) estaba contaminada: el gradiente del coche
   completo incluia cristal ahumado/interior/ruedas con sus propias UV, y
   los pixeles negros tienen G=0 arrastrando la media. No usar de nuevo.

## 2. Test decisivo CERRADO (carsnap3, sesion ALFA 2026-12-04)

El harness `tools/cars/carsnap3.c` + `tools/cars/carsnap3_analyze.py` resolvio
numericamente las dos preguntas, corriendo en este sandbox con raylib 6
`PLATFORM_MEMORY` + rlsw + `LoadImageFromScreen` (este sandbox nuevo no tiene
X11 ni Xvfb, pero PLATFORM_MEMORY corre headless):

- **A. El framebuffer leido sale INVERTIDO en Y y con R/B intercambiados.**
  Dibujando un rectangulo ROJO arriba-izquierda, el pixel leido aparece abajo
  con valor (45,45,205). Corregido con flip-Y + swap R/B, los 4 marcadores de
  mundo caen donde la geometria dice: esfera ROJA (+Y) fila 152 < esfera AZUL
  (suelo) fila 282; cilindro ROJO (frente -Z) fila 179 < cilindro AZUL
  (cola +Z) fila 319. El `ImageFlipVertical` de `carsnap` sigue siendo
  NECESARIO, y el swap R/B de SANDBOX_LIMITACIONES #3 aplica tambien a
  `LoadImageFromScreen` (no solo a `TakeScreenshot`).
- **B. El muestreo V de textura es IDENTIDAD respecto a la imagen almacenada.**
  Cuadro con textura gradiente (fila 0 = rojo) renderizado: la fila 0 de la
  textura aparece en la parte superior del cuadro, es decir v=0 muestrea la
  fila 0 del PNG tal como se guarda/carga. Con la convencion de VDrift (fila
  0 del PNG = v 0, sin flip) y la de glTF (v 0 = fila superior), **la
  conversion correcta es UV crudas SIN flip**, igual que lo ya dictaminado
  para SR. El pipeline de conversion `convert.py` actual (sin flip V) es el
  correcto.
- Capturas de verificacion: `docs/verificacion/carsnap3_raw.png` (crudo) y
  `carsnap3_tex.png` (gradiente de referencia).

Lo unico que sigue pendiente de la maquina real es el veredicto del usuario
con **F7**: `src/model.c` ahora lleva un shader propio del coche con uniform
`uvFlipV` (0 = sin flip, convencion correcta segun este test); F7 lo alterna
en caliente y la telemetria (F1) muestra el estado. Si en maquina real el
coche se ve bien con uvFlipV=0, el caso queda cerrado sin tocar `convert.py`.

## 2b. Pregunta abierta original (historica)

Falta encadenar dos flips para cerrar el diagnostico:

- **A. Orientacion de la captura guardada.** `SANDBOX_LIMITACIONES.md` #4
  dice que RLSW guarda el framebuffer invertido y `carsnap` lo corrige con
  `ImageFlipVertical`. Ese dictamen se verifico con metodos que podrian
  ser ambiguos. Test carsnap3 (15 min): dibujar marcadores en posiciones
  de mundo conocidas (esfera ROJA arriba/+Y, AZUL abajo en el suelo; ROJA
  frente -Z, AZUL cola +Z) y verificar numéricamente donde caen en el PNG.
- **B. Flip V del muestreo RLSW.** El test del gradiente de 1) dice que
  RLSW invierte V *si la captura esta derecha*. Si A demuestra que la
  captura sigue boca abajo, entonces RLSW muestrea identidad y el artefacto
  era otro.

**Resultado practico pendiente en maquina real:** con raw UV el usuario ve
texturas negras/rotas, pero raw UV es lo correcto segun glTF y segun VDrift
(fact 2 y 4). Si RLSW invierte V (fact 4), el sandbox nunca pudo reproducir
lo que el usuario ve. Antes de seguir especulando:

- **Test del usuario (10 s, recomendado):** agregar en `src/model.c` una
  tecla debug (ej. F7) que alterne un uniform `uvFlipV` en el shader del
  coche (`v = 1.0 - v`). El usuario mira el coche en pantalla: el estado
  que se vea bien define la conversion final. Cero ambiguedad.
- Alternativa pasiva: pedir al usuario un screenshot del ae86 actual y
  comparar contra el atlas `TL2/body00.png` (region de parabrisas vs
  pintura) para saber hacia donde muestrea su maquina.

## 3. Estado por coche (veredicto del usuario, pendiente de fix)

| Coche    | Malla  | Texturas                              | Fix previsto |
|----------|--------|---------------------------------------|--------------|
| ae86/TL2 | OK     | rines al reves, resto negro           | convencion UV + bake |
| evo9/ES  | OK     | OK                                    | nada |
| brz/SX   | OK     | interior vacio, cristales chicos, luces grises | luces + cristales |
| s2000/XS | OK     | rotas                                 | convencion UV |
| e30m3/M3 | OK     | rotas                                 | convencion UV |
| r32/NS   | OK     | rines al reves, luces frontales grises | convencion UV + luces |
| rx7fd/M7 | OK     | rotas                                 | convencion UV |
| sr_xz/XZ | OK     | trozos negros en llantas, luces grises | luces + revisar llantas |
| sr_5z/SZ | OK     | detalles blancos que deben ser negros | mapeo de material |
| sr_58/S8 | rota   | faltan paragolpes/zocalo/union de cristales | textura por material-name (no por rollo), remap UV [-1,1] |
| sr_fn/FN | OK     | negras                                | remap UV [-1,1] + CAR_PAINT verde |
| sr_lk4   | OK     | piezas blancas que deben ser oscuras  | mapeo de material |
| sr_v1/V1 | nave   | -                                     | REEMPLAZAR por coche real (SR HI/OT/TU/TW) |
| sr_v3/V3 | nave   | -                                     | REEMPLAZAR por coche real (SR HI/OT/TU/TW) |

Ademas (fuera de coches): escala del coche vs pista pequena y camara de
persecucion muy lejos -> `src/model.c`.
