# PATCH SUGERIDO — Catálogo A2: 6 piezas nuevas en la rotación musical

**Autor:** BRAVO (assets) · **Fecha:** 2026-12-12 · **Para:** ALFA
(dueño de `src/main.c` y `src/options.c`; `audio_sys.c` NO se toca)

## Qué se ingesta (todo ya en `assets/audio/`, CI verde)

| # | Archivo | Pieza / Autor | Portal | BPM | Loop | Costura |
|---|---------|---------------|--------|-----|------|---------|
| 10 | race_jrock_battle.wav | Will you still cry? / まんぼう二等兵 | OpenTracks (5060) | 177 (autor) | 108.5 s | 1.07/0.71 |
| 11 | race_pop_funnyfield.wav | ABSOLUTE FUNNY FIELD / 稿屋 隆 | OpenTracks (209) | ~171 | 90.0 s | 0.97/0.59 |
| 12 | race_funk_trickstyle.wav | Trick style / まんぼう二等兵 | OpenTracks (10367) | 145 (autor) | 90.0 s | 0.82/0.84 |
| 13 | race_cosmic_accel.wav | Cosmic Accelerator / H/MIX (n121) | H/Mix | ~133 | 90.0 s | 1.31/1.97 |
| 14 | menu_nightneon.wav | Neon Purple / 甘茶 | Amacha | ~109 | 90.0 s | 1.04/0.41 |
| 15 | menu_latenight.wav | Late Night Bridge / 甘茶 | Amacha | ~92-109 | 90.0 s | 0.88/0.18 |

FLAG de licencia: `race_cosmic_accel.wav` (H/Mix) es gratis para uso
personal/doujin (venta doujin incluida) pero la venta comercial del juego
requeriría su licencia Professional. Si el admin no la quiere, basta con
NO añadirla en el patch (es la entrada 13).

## Patch sugerido (src/main.c, bloque A1(c) ~línea 78)

```c
-#define MUSIC_PIECES 10
-static const char *kMusicPieceFiles[MUSIC_PIECES - 1] = {
+#define MUSIC_PIECES 16
+static const char *kMusicPieceFiles[MUSIC_PIECES - 1] = {
     "assets/audio/race_eurobeat_fever.wav",
     "assets/audio/race_eurobeat_climax.wav",
     "assets/audio/race_europop_tecnomania.wav",
     "assets/audio/race_techno_drive.wav",
     "assets/audio/race_nightdrive.wav",
     "assets/audio/race_chillwave_night.wav",
     "assets/audio/race_arcade_tune.wav",
     "assets/audio/race_hyperflight.wav",
     "assets/audio/race_funky_house.wav",
+    "assets/audio/race_jrock_battle.wav",
+    "assets/audio/race_pop_funnyfield.wav",
+    "assets/audio/race_funk_trickstyle.wav",
+    "assets/audio/race_cosmic_accel.wav",
+    "assets/audio/menu_nightneon.wav",
+    "assets/audio/menu_latenight.wav",
 };
```

## Patch sugerido (src/options.c, kMusicPieceNames ~línea 120)

```c
 static const char *kMusicPieceNames[] = {
     "ORIGINAL", "FEVER", "CLIMAX", "EUROPOP",
     "TECNODRIVE", "NIGHTDRIVE", "CHILLWAVE", "ARCADE", "HYPERFLIGHT",
-    "FUNKY-HOUSE", "ROTACION"
+    "FUNKY-HOUSE", "JROCK-BATTLE", "POP-FIELD", "FUNK-TRICK",
+    "COSMIC-ACC", "NEON", "LATE-NIGHT", "ROTACION"
 };
```

(los índices guardados en save.c de `vol_musica` 0..10 no se mueven;
ROTACION pasa de índice 10 a 16 — OJO: si hay saves con `vol_musica=10`
guardado como ROTACION, ese valor ahora apunta a JROCK-BATTLE; sugerencia:
en options.c, migrar `vol_musica==10 -> 16` al cargar, o renombrar y
aceptar la re-selección puntual. Veredicto de ALFA.)

## Matiz de rotación (decisión de ALFA)

Con la lista compartida, la rotación de CARRERA (que cicla 1..15) puede
tocar las piezas de menú (14-15). Opciones: (a) aceptarlo — son 2 piezas
chill en la rotación de carrera; (b) que la rotación de carrera cicla
solo 1..13 (una constante más). El patch mínimo es (a).
