# Presupuesto Celeron 847 (Q1)

Objetivo del PLAN-PRODUCTO §3: "Presupuesto Celeron 847: medición de frame, LOD
real, culling, perfil de streaming". El Celeron 847 (2C/2T, 1.1 GHz, Sandy
Bridge) es la máquina mínima declarada del proyecto; el presupuesto objetivo es
**30 fps (33.3 ms/frame)**.

## Metodología

1. **Headless (CPU)**: `tools/bench.c` — recorre la ruta completa (46.2 km) a
   25 m/s con dt=1/60 midiendo cada frame de `JaponSetListener` (que ejecuta
   tráfico + rivales + lluvia + modos J2-J6 + `JaponEnsureTiles` de streaming),
   más micro-benchmarks de `JaponHeightAt` (física) y `JaponProgressAt`
   (IA/modos/ghost). Sin ventana, igual que `japon_test`.
   Compilar y ejecutar:
   ```
   gcc -Wall -Wextra -std=c99 -O2 -I<raylib>/src -Iinclude tools/bench.c \
       src/japon.c src/japon_debug.c src/car.c src/parts.c src/input.c \
       <raylib>/src/libraylib.a -o /tmp/bench -lm -lpthread -ldl -lrt
   /tmp/bench          # desde un directorio con assets/
   ```
2. **In-game (GPU+CPU)**: `JaponPerfLine()` (japon.c) imprime por frame
   `hm | build | tiles | draw` en ms; es el medidor del coste de dibujado,
   horneado de chunks y tiles, que no se puede medir headless (necesita GL).
   Conectarlo a una tecla de debug en main.c si ALFA quiere verlo en pantalla
   (hoy se expone como API).

## Números medidos (host de build: Xeon Platinum 8581C @ 2.30 GHz)

| Métrica | Medido | ×4 (Celeron 847 estimado) |
|---|---|---|
| Carga `JaponLoadData` (una vez) | 19-30 ms | ~120 ms |
| Frame sim+stream (`JaponSetListener`) avg | 0.013 ms | ~0.05 ms |
| Frame sim+stream p95 | 0.014 ms | ~0.06 ms |
| **Peor spike de horneado/streaming** | 0.46-1.13 ms | **~2-4.5 ms** |
| `JaponHeightAt` | 0.16 µs | 0.65 µs (×4 ruedas = 2.6 µs/frame) |
| `JaponProgressAt` | 0.054 µs | 0.22 µs (~30/frame IA+modos = 6.6 µs) |
| Tiles residentes en streaming | 4 de 16 | — |

Factor ×4: conservador para la brecha IPC/frecuencia entre un Sandy Bridge a
1.1 GHz y un Xeon moderno a 2.3 GHz. **Verificar en hardware real cuando sea
posible; los ×4 son estimación, no medición.**

## Veredicto de presupuesto

La simulación completa (física + IA + tráfico + rivales + lluvia + modos +
streaming) consume **< 0.5 % del frame de 33.3 ms** incluso con el factor ×4 y
en el peor spike medido. El presupuesto de frame se juega enteramente en
**dibujo + horneado de chunks de terreno**, que se controla con:

- `JaponSetDrawDistance()` (600-2400 m; el juego puede bajarlo en opciones —
  cada −100 m recorta proporcionalmente chunks y decorado dibujado).
- Culling nocturno (M6): de noche el draw distance efectivo baja con la niebla.
- Binning por chunk de todo el mobiliario/tráfico (farolas, tiendas, basura,
  avisos, marquesinas M10/M11) y cull por distancia (48-500 m) por categoría.
- Ghost/rivales/peatones con `effDist` propio (cull 300-400 m).

## Regla práctica

Si `JaponPerfLine()` muestra `draw + tiles > 25 ms` en el Celeron real, bajar
el draw distance por defecto antes de tocar geometría: es la única palanca que
escala lineal y gratis. El streaming NO es problema (peor spike 4.5 ms
estimados, amortiguables en 2 frames si hiciera falta).
