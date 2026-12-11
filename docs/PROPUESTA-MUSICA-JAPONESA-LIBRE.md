# PROPUESTA: Música japonesa libre para juegos (portales JP, barrido 2026-12-13)

Complemento de `PROPUESTA-ASSETS-OGA.md` y del catálogo A2 actual
(`assets/audio/` + `LICENSES.md`, 9 piezas de rotación ya integradas).
La estética objetivo ya está declarada en `docs/verificacion/musica/README.md`:
**el PATRÓN de Initial D Arcade Stage / TXR / Wangan Midnight (eurobeat,
J-rock instrumental nocturno, synth), nunca los assets**.

## Contexto técnico (invariante, no negociable)

- Formato de ingesta: WAV **90-120 s, 22050 Hz, mono, 16-bit**, costura de
  loop con crossfade (mismo patrón de las 9 adaptaciones existentes; las
  herramientas de adaptación viven junto a `tools/gen_music.py`).
- El motor/bus/fundidos/selector están APROBADOS (DECISIONES 2026-12-06):
  esta propuesta solo aporta piezas al catálogo, no toca `audio_sys.c`.
- Flujo de alta obligatorio por pieza: original descargado guardado en
  `docs/verificacion/musica/` + entrada en `assets/data/creditos.txt`
  (autor, URL, licencia) + guard de CI `gen_creditos sin diff`. Nada entra
  sin licencia verificada **en la página de la propia pieza**.

## Portales japoneses de música libre

Los 4 mayores portales japoneses declaran uso libre en juegos (incluido
comercial en la mayoría de piezas). A diferencia de OGA, la licencia vive
en la página del AUTOR o de la PIEZA, así que la verificación página a
página del barrido OGA sigue siendo el método.

| Portal | URL | Qué tiene | Licencia típica (VERIFICAR POR PIEZA) |
|---|---|---|---|
| Dova-Syndrome | dova-s.jp | El mayor de Japón: miles de pistas con búsqueda por género/mood/tempo. Categorías útiles: ユーロビート (eurobeat), ロック (rock), テクノ/エレクトロ, ドラマティック | Uso libre en juegos (comercial incl.) declarado por pieza; algunas piden crédito o reporte de uso — respetar lo que diga su página |
| Maou Damashii | maoudamashii.com | Clásico japonés: rock, metal, techno, orquestal. Catálogo estable y liviano | Uso libre para juegos declarado a nivel de sitio; crédito apreciado |
| H/Mix Glassism | hmix.net | J-rock / orquestal / cinemático, muy "anime racing" | Uso libre para juegos según página (hay piezas solo-no-comercial) |
| Amacha Music Factory | amachamusic.chagasi.com | Ambiental / tranquilo (menús, resultados) | Uso libre declarado; crédito apreciado |

Búsqueda útil en Dova: filtrar por tempo 140-180 BPM y Mood "爽快/疾走感"
(exhilarating/running feel) — es literalmente el vocabulario del eurobeat
de Initial D.

## Qué buscar (identidad, no parecido literal)

- **Carrera**: eurobeat/J-rock instrumental 150-180 BPM, energía sostenida,
  sin vocales (el loop con voz se nota en la segunda vuelta).
- **Menú/resultados**: city-pop o chillwave nocturno, 90-110 BPM.
- Evitar piezas con solapamientos de campaña, voces lead dominantes o
  cambios de tempo (matan el loop).

## Conversión e ingesta

1. Descargar la fuente original (WAV/MP3) y guardarla tal cual en
   `docs/verificacion/musica/` con su página de licencia anotada.
2. Convertir a WAV 22050 Hz mono 16-bit, recortar a 90-120 s en un punto
   musical (final de frase), aplicar crossfade de costura igual que las
   adaptaciones vigentes.
3. Alta en `assets/audio/` + `LICENSES.md` + `creditos.txt` + CI verde.
4. Integrar al selector A2 como nueva entrada del género que corresponda
   (EUROBEAT/J-RAVE/PHONK/...), sin tocar `audio_sys.c`.

## Cuándo activar

Solo tras veredicto del admin sobre las 9 piezas OGA actuales (backlog #18,
veredicto dividido: motor aprobado, pieza no). Si el veredicto es "meh",
este es el reemplazo con identidad japonesa que OGA no puede dar.
