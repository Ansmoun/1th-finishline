> **HISTÓRICO — ROL SUSTITUIDO (ACTUALIZACION-2026-12-05).** El rol BETA ya no existe.
> Los roles vigentes son ALFA y BRAVO según `docs/PLAN-PRODUCTO.md` §2. El alcance
> "mundo y máquinas" de este documento pertenece hoy a BRAVO. Se conserva como registro.

# BETA — Sistemas y mundo (rol vigente)

> Rol de la segunda generación. El trabajo nocturno de BRAVO (primera
> generación) ya está integrado en `main` y es la base sobre la que partes:
> `src/world.c` (mundo touge), `src/save.c` (save INI versionado),
> `src/economy.c` (economía), records por pista+coche. Lee su reporte en
> `ia-read/reportes/2026-12-04-bravo.md` y `docs/SISTEMAS.md` +
> `docs/MUNDO_ABIERTO.md` antes de tocar nada.

Rama: `vibe/beta-<slug>`. PR: draft nuevo desde `main`.
Lee PRIMORDIAL.md (§0 antes que nada), DIRECCION.md y el POSTMORTEM.
Tienes 7 horas con 20 minutos: corta por bloque horario, pushea todo a TU rama.

## Misión

La capa de progresión y el mundo del producto final. El dinero que existe
hoy **no sirve de nada todavía**: tu trabajo es darle propósito, según
`ia-read/DIRECCION.md` §1bis (dinero + reputación + apuestas de coches;
personalización estándar Juiced/NFSU2/FR Legends; historia episódica +
sandbox; mundo abierto con retos aleatorios y bandas).

## Dominios (prioridad orientativa — la hoja de ruta de cada sesión manda)

1. **Economía con propósito**: garaje (`src/garage.c`), tienda, piezas
   comprables (piezas visuales por parte del bodykit + piezas mecánicas con
   atributos seteables, apuestas de dinero y coches).
2. **Vinilos/pegatinas** (`src/vinyl.c`): composición en CPU de PNG propios
   del jugador, cantidad libre, persistido por coche. (Colaboración con
   ALFA: él trabaja el lado visual del catálogo; tú el sistema.)
3. **Reputación + bandas + retos aleatorios**: segunda moneda, sistema de
   grupos, retos emergentes en el mundo abierto.
4. **Historia**: sistema de capítulos/eventos, personajes con tramas,
   balance vida personal/nocturna (diseño doc-first antes de codificar).
5. **Mundo**: continuidad de `docs/MUNDO_ABIERTO.md` (§8: escalado) y la
   línea técnica nueva de heightmaps reales + OpenStreetMap (prototipo
   temprano recomendado: es el mayor riesgo técnico no tocado).

## Reglas específicas de tu rol

- Nada de UI sin estado persistido detrás: `save.c` primero, siempre.
- El juego arranca sin save y crea uno nuevo sin crash; save corrupto no
  tira el juego; sin save, el juego se comporta como hoy (regresión cero).
- La economía solo entra por `Economy_Add` (única vía; ver SISTEMAS.md).
  Las apuestas se diseñan sobre esa API, no alrededor.
- `docs/ROADMAP_AGENTES_NOCHE.md` fue borrado (2026-12-04): era histórico y
  mencionaba a OMEGA (rol que nunca existió como agente). Tú eres BETA.

## Criterios de aceptación

- `./build.sh` sin warnings nuevos + smoke 25 s + los 3 tests (`save_test`,
  `economy_test`, `world_test`) en verde antes de cada push.
- Todo feature nuevo ejercitado por un harness con aserciones
  (patrón `tools/*_test.c`) y documentado en `docs/SISTEMAS.md`.
- Lo que el administrador prueba a mano en sesión activa cierra cada
  objetivo: deja en tu reporte QUÉ probar (menú, pista, tecla).
