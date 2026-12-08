# Sistemas persistentes y economía

Documento de referencia de los sistemas no-gráficos añadidos en la sesión
nocturna de la primera generación de agentes, ya integrada en main). Todo lo aquí descrito está
ejercitado por los harness `tools/save_test.c` (28 aserciones) y
`tools/economy_test.c` (13 aserciones).

## 1. Save versionado (`src/save.c`, `include/save.h`)

### 1.1 Formato del archivo

Ruta: `build/save.ini` (texto INI, codificación UTF-8/ASCII, finales de
linea `\n`). Primera linea: `ver=1` (`SAVE_VERSION`). Si `ver` falta o es
desconocida, el cargador ignora las secciones que no reconozca y conserva
las que sí (migración tolerante: un save corrupto nunca tira el juego).

```
ver=1

[money]
amount=12345

[options]
<clave>=<valor entero>        (p.ej. msaa=2, vsync=1, volume=4)

[input]
accelerate=<glKeyCode>
brake=<glKeyCode>
left=<glKeyCode>
right=<glKeyCode>
handbrake=<glKeyCode>
nitro=<glKeyCode>             (solo se escriben acciones remapeadas)

[car:<carId>]
color=<índice de color>

[record:<pista>|<coche>]
best=<segundos con 3 decimales>

[verdict:<clave>]
verdict=<0|1|2>               (0=sin dictamen, 1=PASA, 2=NO)
note=<texto libre, hasta 190 bytes>
```

Límites: `carId` 128 bytes, `pista` 96 bytes, `clave` de verdict 196,
`note` 190. Las claves de sección `[car:...]` y `[record:...]` se parten
por el primer `|` para record (`pista|coche`); un `carId` nunca contiene
`|`, `:` ni `[`.

### 1.2 Escritura y ciclo de vida

- `SaveInit()`: carga el INI si existe; después importa los dictamenes
  heredados de `build/cars_verdicts.txt` (TSV `clave\tPASA|NO\tnota`,
  formato del visor pre-save) SOLO si la clave no existía ya; marca dirty
  para que la primera autosave los persista en el INI. El `.txt` original
  no se borra (fuente de verdad histórica del visor).
- `SaveAutosave(dt)`: acumula tiempo; cada 10 s con `dirty` persiste.
  Llamado cada frame desde `main.c`.
- `SavePersist()`: escritura **atómica** — escribe `build/save.ini.tmp`
  completo y hace `rename(2)` sobre `save.ini`. Un corte de luz a mitad de
  escritura deja el INI anterior intacto.
- `SaveIsDirty()`: los setters marcan dirty; nada escribe si no hubo
  cambios.

### 1.3 API única

Todo el acceso pasa por `Save*` (nunca por leer el archivo directamente):
dinero (`SaveGetMoney`/`SaveAddMoney`/`SaveSetMoney`), opciones enteras,
remapeo de acciones, records por pista+coche, color por coche, tuning
visual por coche (`SaveSetCarTuning`/`SaveGetCarTuning`: spoiler, color
del alerón y set de llantas bajo `[car:<id>]`; el parser es
find-or-create y tolera saves viejos sin las claves nuevas) y dictámenes
del visor. `Economy_Add()` es la única vía de entrada de dinero en el
juego y termina en `SaveAddMoney`. El garaje persiste tinte (C) y tuning
(T/Y/U) en el acto; al cargar un coche, `LoadSlotModel` restaura ambos.

## 2. Economía (`src/economy.c`, `include/economy.h`)

Precios y pagos estáticos en C (sin archivos de datos): base de vuelta
100, bonificación por vuelta limpia 50, tabla de pago por posición
1..8 = 500, 400, 320, 260, 210, 170, 140, 120, y drift a razón de
2 créditos por punto.

Única vía de entrada de dinero: `Economy_Add(cantidad)` → `SaveAddMoney`.
El flujo de una vuelta lo orquesta `Economy_OnLapComplete(lapTime,
position)` (llamado desde `main.c`): liquida base + pago por posición +
bonificación de vuelta limpia (si `Economy_NoteWallHit` no la marcó
sucia) + drift acumulado (`Economy_AddDrift`, `driftAmount * velocidad *
dt`, techo interno 5000 puntos) en un único `Economy_Add`. El drift
pendiente se consulta con `Economy_DriftPending`.

El HUD muestra el dinero en solo lectura (`DrawMoneyHud`); no hay gasto
todavía (vinilos/garaje pagarán con `Economy_Add` negativo cuando
existan).

## 3. Tuning visual (`src/tuning.c`, `include/model.h`)

Piezas estéticas por coche, todas paramétricas o CC0, sin comprar (aún no
hay gasto en economía). Cada `ModelSlot` lleva un `TuningState`.

### 3.1 Alerones paramétricos

Generados en C desde la bbox del GLB ( Builder/BuilderBox ): variantes
`TUNING_SPOILER_COUNT` = 3 además de "oem" (sin pieza): ducktail, GT y
biplano. Sockets genéricos para coches stock (frente = -Z, cola = +Z);
el dibujo (`TuningDraw`) se inserta dentro del mismo transform que el
cuerpo (traslación `ox,oy,oz` del slot). 4 colores (carbono, blanco,
rojo, negro). Teclas en el garaje (`src/select.c`): **T** cicla variante,
**Y** cicla color.

### 3.2 Llantas reemplazables (Kenney Car Kit, CC0)

8 sets en `assets/tuning/llantas/` (GLB sueltos, 27-37 KB c/u +
`Textures/colormap.png`); procedencia y verificación de licencia en su
`LICENSES.md`. Tecla **U** en el garaje: `TuningCycleWheels` cicla
0 = originales, 1-8 = sets Kenney; el estado se muestra en la línea
"llantas:" del garaje.

Reglas de implementación (respetan PRIMORDIAL #7 y #8):

- Los GLB Kenney se cargan UNA vez a un cache estático
  (`WheelSetBase`, vía `ModelTryLoadRel`); nunca se liberan.
- El mesh de cada rueda se HORNEA por coche: copia independiente de
  arrays, escalada al diámetro original medido del sub-Modelo antes del
  primer swap (`wheelDia`), subida con `UploadMesh`. El transform lo
  sobrescribe `ModelDrawWheels` cada frame, así que la escala no puede
  ir en transform.
- Los sub-Modelos originales comparten buffers/materiales del padre:
  se respaldan (`wheelOrig`) y restauran con `memcpy`; JAMÁS
  `UnloadModel`/`UnloadMesh` sobre ellos.
- Los materiales del cache son compartidos: cada rueda horneada clona
  en profundidad `materials`+`maps` para poder aplicar el tinte del
  coche (mismo criterio que `ApplyTint`: solo materiales con textura
  albedo). El tinte se re-aplica con `TuningRebakeWheels` al cambiar el
  color con **C**.
- Liberación: solo los meshes/materiales horneados; `TuningResetWheels`
  los descarta y restaura los originales. Se llama desde
  `ModelUnloadAll` y de forma defensiva en `LoadSlotModel`.

Verificación: harness fuera del repo cicla 0→8→0 en los 14 coches sin
crash, con restauración byte-idéntica al set 0 (md5); capturas de
muestra en `docs/verificacion/tuning/`.

### 3.3 Modo vinilo en el garaje (`src/vinyl.c`, `src/select.c`)

Edición de decals sobre el albedo del coche (bake CPU + `UpdateTexture`;
detalles del pipeline y patologías en `docs/TECNICAS.md` §2-§3).

- Teclas de edición: flechas mueven el decal, **S/A** escala, **R** rota
  (pasos de 90°), **F** refleja horizontalmente.
- Miniatura: el panel MODO VINILO dibuja el decal seleccionado con
  `VinylGetTexture` (copia reescalada a ≤256 px subida a GPU una vez y
  cacheada) y `DrawTexturePro` preservando el aspecto.
- Gating de input: con `v->editMode` activo (`vinylEditing`), las teclas
  **C/T/Y/U** de tinte/alerón/llantas se ignoran; el foco es exclusivo
  del decal y no se cambia de coche sin querer.
- Persistencia: por coche en `save.ini`, dentro de `[car:<carId>]`
  (claves `vinyl`, `vx`, `vy`, `vsc`, `vrot`, `vflip`; `SaveSetCarVinyl`).

## 4. Opciones (`src/options.c`)

Menú de opciones del juego; cada opción persiste como entero en
`[options]` vía `SaveSetOptionInt` y se restaura en `OptionsApplyPersisted`
tras `AudioSysInit`.

- **Volumen** (`OPT_VOLUME`): 5 niveles 0/25/50/75/100 %
  (`kVolumeLevels` → `SetMasterVolume`). Persistida como `volume=N`
  con N en 0..4 (`VOLUME_N`), por defecto el máximo. Ciclo con izq/der
  en el propio menú.
- Resto de opciones previas: msaa, vsync, distancia de dibujado.


## 5. Creditos de assets en pantalla (`src/credits.c`)

Obligacion de licencia (22 VRM de VRoid Hub exigen credito obligatorio)
convertida en feature: menu EXTRAS tecla **C** abre un overlay
scrollable (arriba/abajo con repeticion, SHIFT rapido, C/ESC cierra).

- Datos: `assets/data/creditos.txt` (1 linea = 1 credito; lineas
  `== SECCION` en dorado), generado por `tools/gen_creditos.py` desde
  `docs/personajes/vroid_hub/CREDITS.md` + `assets/cars/LICENSES.md` +
  `assets/tuning/llantas/LICENSES.md`. NO editar el txt a mano:
  regenerar (`python3 tools/gen_creditos.py`); el CI falla si el txt
  commiteado difiere del regenerado.
- Carga tolerante: archivo ausente o vacio -> aviso en pantalla, el
  juego sigue (mismo criterio que frases.txt).
- Limites: 256 lineas x 224 chars (truncado seguro), fuera de rango
  devuelve NULL. La fuente actual no tiene glifos CJK: los titulos
  japoneses se ven como '?', los nombres canonicos viven en CREDITS.md.
- Los 2 VRM sin ficha verificada (Alan, sin-metadatos) NO estan en el
  txt: no se inventa atribucion (ver
  `docs/personajes/INVENTARIO_21.md`, trazabilidad).
