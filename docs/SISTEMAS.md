# Sistemas persistentes y economía

Documento de referencia de los sistemas no-gráficos añadidos en la sesión
nocturna de BRAVO (ver `ia-read/BRAVO.md`). Todo lo aquí descrito está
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
<clave>=<valor entero>        (p.ej. msaa=2, vsync=1, volume=8)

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
remapeo de acciones, records por pista+coche, color por coche y dictámenes
del visor. `Economy_Add()` es la única vía de entrada de dinero en el
juego y termina en `SaveAddMoney`.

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
