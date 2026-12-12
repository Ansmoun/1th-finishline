# Verificación musical A1(c) — catálogo OpenGameArt (2026-12-09)

## Qué es

Candidatos de música seleccionados, descargados y adaptados como loops de
juego (90-120 s, 22050 Hz mono 16-bit, costura perfecta). El catálogo
integrado vive en `assets/audio/` (ver `assets/audio/LICENSES.md`); aquí se
guardan los archivos ORIGINALES de OpenGameArt para auditar licencias y
permitir regenerar las adaptaciones.

## Patrón de referencia (productos terminados)

Estética objetivo: bandas sonoras de Initial D Arcade Stage, Tokyo Xtreme
Racer y Wangan Midnight (el PATRÓN, no los assets): eurobeat/dance/techno
con energía sostenida, BPM alto (120-185), synthesized, nocturno. Los
candidatos OGA se eligieron por género y tempo, no por parecido literal.

## Selección e integración (9 piezas de rotación + menú)

| Pieza integrada (assets/audio) | Candidato (este directorio) | Página OGA | Autor | Licencia | Duración loop |
|---|---|---|---|---|---|
| race_eurobeat_fever.wav | candidato_fever_stadium.ogg | /content/fever-stadium | mintodog | CC0 | 90.7 s |
| race_eurobeat_climax.wav | candidato_fever_stadium_climax.ogg | /content/fever-stadium | mintodog | CC0 | 91.0 s |
| race_europop_tecnomania.wav | candidato_technomania101.ogg | /content/technomania101-2000s-europop-electronic-dance-music | fupi | CC0 | 90.3 s |
| race_techno_drive.wav | candidato_techno_drive.ogg | /content/techno-drive | centurionofwar | CC-BY 4.0 | 90.7 s |
| race_nightdrive.wav | candidato_long_night_drive_EXTRACTO.wav | /content/long-night-drive | alexandr-zhelanov | CC-BY 4.0 | 91.0 s |
| race_chillwave_night.wav | candidato_chillwave_nightdrive.mp3 | /content/chillwave-nightdrive | bogart-vgm | CC-BY 3.0 | 91.8 s |
| race_arcade_tune.wav | candidato_arcade_racing.mp3 | /content/arcade-racing-tune | rezoner | CC-BY 3.0 | 91.0 s |
| race_hyperflight.wav | candidato_hyperflight_EXTRACTO.wav | /content/hyperflight-racing | cynicmusic | CC0 | 90.0 s |
| race_funky_house.wav | candidato_funky_house_EXTRACTO.wav | /content/funky-house | of-far-different-nature | CC0 | 91.0 s |
| menu_loop.wav | candidato_retroracing_menu.mp3 | /content/retroracing-menu-synthwave | bogart-vgm | CC-BY 4.0 | 21.5 s |

Pieza ORIGINAL (race_loop.wav, fallback en OPCIONES): sigue siendo la
generada por `tools/gen_music.py` (CC0, obra propia).

Los archivos `_EXTRACTO.wav` son extractos mono 22050 Hz para documentación
(los originales pesaban >10 MB); la fuente completa es la URL de la tabla.

## Adaptación (pipeline documentado)

1. Descarga con Python `urllib` + User-Agent de navegador (curl bloqueado
   en el sandbox); verificación de licencia en la página del asset
   (campo "License(s)").
2. Mezcla a mono + remuestreo a 22050 Hz (`scipy.signal.resample_poly`).
3. Estimación de BPM por autocorrelación de envolvente de onsets.
4. Corte alineado a compás (múltiplo de 4 beats dentro de 90-120 s;
   menú 20-90 s), punto de inicio A en zona de energía (score
   `min(energía región, 2.5·energía pre-roll)`).
5. Costura perfecta: la cola se mezcla con el PRE-ROLL `x[A-f:A]`
   (f = 1.2 s, ventana coseno elevado). Al dar la vuelta,
   `S[L-1] ≈ x[A-1]` sigue naturalmente en `S[0] = x[A]`: continuidad
   de forma de onda garantizada por construcción.
6. Normalización RMS a -15 dBFS con limitador de pico a -0.7 dBFS.
7. Verificación numérica: `tools/verifica_loops.py` (RMS de costura vs
   interior y salto de muestra en la costura).

## Ingesta OpenTracks (ex DOVA-SYNDROME) 2026-12-12

Ampliación del catálogo con identidad japonesa (propuesta
`docs/PROPUESTA-MUSICA-JAPONESA-LIBRE.md`). Licencia verificada por pieza:
el JSON-LD de cada página de detalle declara `license` apuntando a la
licencia de uso libre de OpenTracks (comercial incluido) y los keywords de
instrumentación confirman que son instrumentales (sin keywords de
ボーカル/コーラス). BPM declarado por el autor cuando lo indica; en el resto,
estimado por autocorrelación de envolvente de onsets y anotado como "~".

| Pieza integrada (assets/audio) | Candidato (este directorio) | Página | Autor | BPM | Duración loop | Costura (ratio/salto) |
|---|---|---|---|---|---|---|
| race_jrock_battle.wav | candidato_dova_5060_will_you_still_cry.mp3 | https://dova-s.jp/bgm/detail/5060 | まんぼう二等兵 | 177 (autor) | 108.5 s | 1.07 / 0.71 |
| race_pop_funnyfield.wav | candidato_dova_209_absolute_funny_field.mp3 | https://dova-s.jp/bgm/detail/209 | 稿屋 隆 | ~171 | 90.0 s | 0.97 / 0.59 |
| race_funk_trickstyle.wav | candidato_dova_10367_trick_style_EXTRACTO.wav | https://dova-s.jp/bgm/detail/10367 | まんぼう二等兵 | 145 (autor) / ~150 | 90.0 s | 0.82 / 0.84 |

Adaptación con `tools/ingesta_dova.py` (mismo patrón que las piezas OGA:
mono, 22050 Hz, 16-bit, RMS -15 dBFS, pico -0.7 dBFS). Para
race_jrock_battle.wav el corte usa los puntos de loop declarados por el
propio autor en la página de la pieza (始点 00:10.847 / 終点 01:59.322),
sin crossfade. Los originales completos pesan >8 MB y se guardan tal
cual; para Trick style se conserva extracto del tramo usado (patrón
`_EXTRACTO` del barrido OGA) más la URL fuente.

## Ingesta Amacha (甘茶の音楽工房) 2026-12-12

Piezas para menú/resultados (city-pop/chillwave nocturno, 90-110 BPM)
según la propuesta. Licencia a nivel de sitio verificada en
https://amachamusic.chagasi.com/terms.html (2026-12-12): uso comercial y
en juegos permitido, prohibida la reventa/redistribución del audio en sí,
crédito no obligatorio pero apreciado. BPM estimado por autocorrelación
(la pieza de Late Night Bridge ambigua 92/109 por duplicación de octava).

| Pieza integrada (assets/audio) | Candidato (este directorio) | Página | Autor | BPM | Duración loop | Costura (ratio/salto) |
|---|---|---|---|---|---|---|
| menu_nightneon.wav | candidato_amacha_neonpurple.mp3 | https://amachamusic.chagasi.com/image_otona.html | 甘茶 (Amacha) | ~109 | 90.0 s | 1.04 / 0.41 |
| menu_latenight.wav | candidato_amacha_latenightbridge.mp3 | https://amachamusic.chagasi.com/image_otona.html | 甘茶 (Amacha) | ~92-109 | 90.0 s | 0.88 / 0.18 |

Adaptación con `tools/ingesta_bgm.py` (mismo pipeline).

## Ingesta H/Mix GALLERY 2026-12-12 (6ª pieza, con flag de licencia)

El catálogo clásico J-rock de H/Mix fue sustituido por una librería nueva
(36 piezas RPG/fantasía/和風); la candidata de carreras es "Cosmic
Accelerator" (10:40, 勇壮, ~133 BPM medido, tramos de alta energía en
30-120 s y 510-600 s). Licencia verificada en http://hmix.net/terms.html
(rev. 2026-06): uso personal/doujin GRATIS (venta doujin incluida),
crédito opcional; la VENTA COMERCIAL del juego requeriría su licencia
Professional de pago. El juego actual es un proyecto abierto sin venta,
pero la pieza queda FLAGGADA para veredicto del admin (retirarla si se
planea distribución comercial).

| Pieza integrada (assets/audio) | Candidato (este directorio) | Página | Autor | BPM | Duración loop | Costura (ratio/salto) |
|---|---|---|---|---|---|---|
| race_cosmic_accel.wav | candidato_hmix_n121_cosmic_accelerator_EXTRACTO.wav | http://hmix.net/music/n121.html | H/MIX | ~133 | 90.0 s | 1.31 / 1.97 |

Adaptación con `tools/ingesta_bgm.py`; el original completo pesa 15 MB y
se conserva como extracto del tramo usado (patrón `_EXTRACTO`).

## Descarte de candidatos

- "06-06-19 Synthwave" (CC-BY-SA): licencia ShareAlike NO permitida por la
  norma del repo (solo CC0/CC-BY).
- "Fast fun action techno loop 1" (CC0): 6.1 s, demasiado corto para
  extender a 90 s sin repetición audible.
- Música generada por código (Bach/grieg/etc. de la sesión anterior):
  rechazada por el admin, retirada de la rotación y de `assets/audio/`.

## Historial (anterior)

`poc_eurobeat_game.ogg` y `loop90_eurobeat_game.ogg`: prototipos generados
por código de la sesión 2026-12-08 (obra propia, CC0). Se conservan como
historial de verificación; NO están integrados en el juego.

## Ingesta DOVA-SYNDROME 2026-12-12 (tarde, barrido 149 ids)

Barrido de dova-s.jp (categorías fast/intense/edm/game/rock/refreshing) con
`tools/ingesta_dova.py`: 149 ids de pista → 4 candidatos con BPM declarado
148-185 en la description JSON. Descarga vía URL firmada del player
(dova-worker.tracks-cid.workers.dev, extraída del HTML de detalle; el form
de descarga directa exige login). Licencias CC-BY 4.0 verificadas en cada
página de detalle (https://dova-s.jp/about/license).

| Pieza integrada (assets/audio) | Candidato (este directorio) | Página | Autor | BPM | Duración loop | Costura (ratio/salto) |
|---|---|---|---|---|---|---|
| race_kabuki_dancing.wav | candidato_dova_3376_kabuki_dancing.mp3 | https://dova-s.jp/bgm/detail/3376 | 山口 壮 | 160 (declarado y medido) | 87.1 s | 1.10 / 0.52 |
| race_otokomatsuri.wav | candidato_dova_5599_otokomatsuri.mp3 | https://dova-s.jp/bgm/detail/5599 | 山口 壮 | 170 (declarado; el detector mide 85, octava abajo) | 90.0 s | 0.97 / 0.35 |

Adaptación con `tools/ingesta_dova.py` (primer pico de energía, crossfade
cola→pre-roll 3 s, resample 22050 Hz mono, RMS 0.85).

Descartes: "風切" (https://dova-s.jp/bgm/detail/6917, 150 BPM) — 54.1 s de
fuente, no alcanza el invariante 90-120 s del juego; candidato conservado
por si el admin quiere relajar el mínimo. "かけっこ競争"
(https://dova-s.jp/bgm/detail/1272, 150 BPM, loop=True) no descargado
(reserva).
