# assets/audio — Música y SFX

Catálogo T2 (2026-12-13): las piezas de OpenGameArt y las generadas
procedimentalmente fueron BORRADAS (queja del admin). Reemplazos desde
OpenTracks (ex DOVA-SYNDROME, foro japonés — mismo origen que las piezas
aprobadas J-Rock Battle / Fun-Trick / POP-Field), adaptadas a loop de juego
(90-120 s, 22050 Hz mono, costura con crossfade cola→cabeza; adaptación con
`tools/adaptar_musica.py`, verificada con `tools/music_loop_test`).
Se conservan las piezas aprobadas por el admin.

Adaptación propia (búsqueda de corte, loop con crossfade, remuestreo, mezcla
a mono, normalización RMS): no altera la licencia del origen. Atribución
obligatoria para CC-BY (la CI la verifica con `gen_creditos`).

| Archivo       | Origen                                          | Licencia |
|---------------|-------------------------------------------------|----------|
| race_tsuisekisha.ogg | OpenTracks (ex DOVA-SYNDROME): "追跡者" de まんぼう二等兵 — https://opentracks.com/bgm/detail/5160 (adaptado: loop 100.4 s, corte al 12%) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_jodou_katharsis.ogg | OpenTracks (ex DOVA-SYNDROME): "情動カタルシス" de まんぼう二等兵 — https://opentracks.com/bgm/detail/6391 (adaptado: loop 99.1 s, corte al 12%) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_ride_out.ogg | OpenTracks (ex DOVA-SYNDROME): "Ride out" de まんぼう二等兵 — https://opentracks.com/bgm/detail/8861 (adaptado: loop 99.6 s, corte al 12%) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_noesis.ogg | OpenTracks (ex DOVA-SYNDROME): "Noesis" de まんぼう二等兵 — https://opentracks.com/bgm/detail/11755 (adaptado: loop 99.6 s, corte al 12%) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_summer_triangle.ogg | OpenTracks (ex DOVA-SYNDROME): "SUMMER TRIANGLE" de しゃろう — https://opentracks.com/bgm/detail/12983 (adaptado: loop 99.0 s, corte al 12%) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_tezcaster.ogg | OpenTracks (ex DOVA-SYNDROME): "極東の羊、テレキャスターと踊る" de しゃろう — https://opentracks.com/bgm/detail/13138 (adaptado: loop 93.1 s, corte al 12%) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_oikoshire.ogg | OpenTracks (ex DOVA-SYNDROME): "追い抜け駆け抜けろ!的なBGM" de 鷹尾まさき(タカオマサキ) — https://opentracks.com/bgm/detail/2151 (adaptado: loop 92.0 s, corte al 12%) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_jrock_battle.ogg | OpenTracks (ex DOVA-SYNDROME): "Will you still cry?" de まんぼう二等兵 — https://dova-s.jp/bgm/detail/5060 (adaptado: loop 108.5 s en los puntos de loop declarados por el autor, 10.847-119.322 s) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_pop_funnyfield.ogg | OpenTracks (ex DOVA-SYNDROME): "ABSOLUTE FUNNY FIELD" de 稿屋 隆 — https://dova-s.jp/bgm/detail/209 (adaptado: loop 90.0 s, pre-roll 1.2 s) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_funk_trickstyle.ogg | OpenTracks (ex DOVA-SYNDROME): "Trick style" de まんぼう二等兵 — https://dova-s.jp/bgm/detail/10367 (adaptado: loop 90.0 s, pre-roll 1.2 s) | Licencia de uso libre de OpenTracks (https://opentracks.com/help/articles/license/), comercial incluido |
| race_cosmic_accel.ogg | H/MIX GALLERY: "Cosmic Accelerator" (n121) — http://hmix.net/music/n121.html (adaptado: loop 90.0 s del tramo 519.4-609.4 s, pre-roll 1.2 s) | Términos H/Mix (http://hmix.net/terms.html, rev. 2026-06): uso personal/doujin gratis (venta doujin incluida), crédito opcional; la venta comercial-profesional del juego requeriría su licencia de pago — PENDIENTE de veredicto del admin |
| race_kabuki_dancing.ogg | DOVA-SYNDROME: "歌舞伎ダンシング" de 山口 壮 — https://dova-s.jp/bgm/detail/3376 (adaptado: loop 87.1 s con crossfade, RMS 0.85) | CC-BY 4.0 (DOVA-SYNDROME, comercial incluido) |
| race_otokomatsuri.ogg | DOVA-SYNDROME: "漢祭り" de 山口 壮 — https://dova-s.jp/bgm/detail/5599 (adaptado: loop 90.0 s con crossfade, RMS 0.85) | CC-BY 4.0 (DOVA-SYNDROME, comercial incluido) |
| race_funky_house.ogg | OpenGameArt: "Funky House" de Of Far Different Nature — https://opengameart.org/content/funky-house (adaptado: loop 91.0 s) | CC0 1.0 (conservada: aprobada por el admin para menús/historia) |
| menu_nightneon.ogg | Amacha Music Factory (甘茶の音楽工房): "Neon Purple" — https://amachamusic.chagasi.com/image_otona.html (adaptado: loop 90.0 s, pre-roll 1.2 s) | Uso libre en juegos declarado por Amacha (https://amachamusic.chagasi.com/terms.html), comercial incluido, crédito apreciado |
| menu_latenight.ogg | Amacha Music Factory (甘茶の音楽工房): "Late Night Bridge" — https://amachamusic.chagasi.com/image_otona.html (adaptado: loop 90.0 s, pre-roll 1.2 s) | Uso libre en juegos declarado por Amacha (https://amachamusic.chagasi.com/terms.html), comercial incluido, crédito apreciado |
| sfx/ui/ui_nav.ogg | OpenGameArt: "Interface Sounds" de Kenney — https://opengameart.org/content/interface-sounds (click_002, sin adaptar) | CC0 1.0 |
| sfx/ui/ui_confirm.ogg | OpenGameArt: "Interface Sounds" de Kenney — https://opengameart.org/content/interface-sounds (confirmation_001, sin adaptar) | CC0 1.0 |
| sfx/ui/ui_back.ogg | OpenGameArt: "Interface Sounds" de Kenney — https://opengameart.org/content/interface-sounds (close_001, sin adaptar) | CC0 1.0 |
| sfx/ui/ui_cash.ogg | OpenGameArt: "Interface Sounds" de Kenney — https://opengameart.org/content/interface-sounds (drop_001, sin adaptar) | CC0 1.0 |
| sfx/*.wav | Generado por `tools/gen_sfx.py` (derrape/viento/lluvia/choques, loops y golpes) | CC0 1.0 |
