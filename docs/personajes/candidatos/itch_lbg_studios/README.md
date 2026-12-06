# Candidatos de personaje — LBG Studios (itch.io, CC0)

Fuente: https://sdesharches.itch.io/cyber-fantasy-avatar-pack-1
Descargados en sandbox el 2026-12-06 con la receta de `docs/TECNICAS.md` §1.5
(endpoint `POST /<slug>/file/<upload_id>`). Dos packs del mismo autor (LBG Studios):

- **Cyber-Fantasy Avatar Pack #1** (zip 1): Nova Valkyrie, Kael Ronin, Lyra Archmage, Shade Demon.
- **Dark Sci-Fi Pack 02** (zip 2): Zero Assassin, Vega Pilot, Orion Striker, Nyx Operator.

Licencia: **CC0 1.0 Dominio Público** (uso comercial, juegos, recolor y reventa
permitidos; texto original en el `LICENCE.txt` de cada carpeta). Base común:
`Base_Vita_CC0.vrm` (kitbash/remix con accesorios).

## Qué hay aquí

- `<nombre>/thumbnail.png` + `LICENCE.txt` + `FICHE_BOUTIQUE.md` (ficha original FR/EN
  con especificaciones) para los 8 avatares.
- 2 VRM de muestra completos para banco de pruebas del pipeline (los 8 VRMs suman
  ~118 MB; los demás se re-descargan con la receta, zips guardados fuera del repo):
  - `LBG_Nova_Valkyrie/LBG_Nova_Valkyrie.vrm` (13,8 MB, ~27.614 tris, 155 huesos)
  - `DarkSciFi_Pack02_Vega_Pilot/DarkSciFi_Pack02_Vega_Pilot.vrm` (14,6 MB)
- `banner_cyberfantasy.png` / `banner_darkscifi.png` (previews oficiales del pack).
- `hoja_contacto_lbg.png` — los 8 en una cuadrícula para veredicto rápido.

## Datos técnicos relevantes (de las fichas)

- VRM 1.0, esqueleto humanoide estándar 155 huesos (compatible Mixamo/VRMA).
- ~27.000 tris por avatar (mid-poly; NUESTRO objetivo P1 pide menos — hay que
  optimizar antes de pensar en juego, y el P0 #14 de renderizado aplica igual).
- Materiales separados (`SKIN`, `HAIR`, `Tops`, `Bottoms`, `Shoes`) → recolor
  por el mismo método ya probado en `../vroid_recolor/`.
- El `*_godot.glb` incluido en el zip está ROTO (132 bytes, escena vacía):
  utilizable solo el `.vrm`.

## Veredicto visual inicial (IA, 2026-12-06 — pendiente del veredicto del admin)

Estilo **anime cyber-fantasy / dark sci-fi**, apariencia mid-poly limpia.
Encaje estético PARCIAL: el nivel de detalle y el estilo anime son compatibles
con la decisión vigente (mid-poly anime PS2), pero la temática (alas, halos,
armas, demonios) es ajena al mundo touge/JDM. Sin recolor fuerte de ropa ni
sustitución de accesorios no pasan como estudiantes de touge. Como banco de
pruebas del pipeline VRM (backlog P4 #14) son MUY superiores a la media: rig
estándar, topología limpia, materiales separados.
